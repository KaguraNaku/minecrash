# frozen_string_literal: true

require 'open3'
require 'rexml/document'
require 'yaml'

def tracked_paths(*args)
  output, status = Open3.capture2('git', *args)
  abort 'Could not read the candidate file list' unless status.success?
  output.split("\0")
end

# Check intermediate commits as well as the final tree. Avoid logging private paths.
changed = tracked_paths('log', '--format=', '--name-only', '--no-renames', '-z',
                        "#{ENV.fetch('BASE')}..HEAD")
files = tracked_paths('ls-files', '-z')

# Validate the destination before Public CI initializes the optional checkout.
manifest = <<~CONFIG
  [submodule "ext"]
  \tpath = ext
  \turl = https://github.com/KaguraNaku/minecrash-ext.git
CONFIG
links = tracked_paths('ls-files', '--stage', '-z').filter_map do |entry|
  metadata, path = entry.split("\t", 2)
  path if metadata.start_with?('160000 ')
end
abort 'Expected only the pinned Minecrash EXT submodule' unless
  links == ['ext'] && !File.symlink?('.gitmodules') && File.binread('.gitmodules') == manifest

private_path = %r{(?:\A|/)(?:tests?|\.aws|\.codex|\.agents|\.ssh)(?:/|\z)|
                   (?:\A|/)\.env(?!\.example\z)(?:\.|\z)|
                   (?:\A|/)(?:tst_.*|.*_test)\.(?:cpp|h)\z}ix
abort 'Private files detected in the public history' if (files | changed).any? { |f| f.match?(private_path) }

Dir['.github/workflows/*.{yml,yaml}'].each { |path| YAML.parse_file(path) }
catalogs = files.grep(%r{\Atranslations/.*\.ts\z})
abort 'No translation catalogs found' if catalogs.empty?

catalogs.each do |path|
  xml = REXML::Document.new(File.read(path))
  messages = xml.get_elements('TS/context/message')
  abort "No messages in #{path}" if messages.empty?
  messages.each do |message|
    source = message.elements['source'].text.to_s
    translation = message.elements['translation']
    variants = translation.get_elements('numerusform')
    variants = [translation] if variants.empty?
    placeholders = /%L?(?:[1-9][0-9]?|n)/
    variants.each do |variant|
      text = variant.text.to_s
      if text.strip.empty? || text.scan(placeholders).sort != source.scan(placeholders).sort
        abort "Missing translation or mismatched placeholders in #{path} for #{source.inspect}"
      end
    end
  end
end
