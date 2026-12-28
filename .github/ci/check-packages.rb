# frozen_string_literal: true

require 'json'

version = File.read('packaging/version').strip
abort 'Expected a numeric major.minor.patch version' unless version.match?(/\A\d+\.\d+\.\d+\z/)
if ENV['GITHUB_REF_TYPE'] == 'tag' && ENV.fetch('GITHUB_REF_NAME') != "v#{version}"
  abort 'The selected tag does not match packaging/version'
end

expected = [
  "minecrash_#{version}-1ubuntu26.04_amd64.deb",
  "minecrash_#{version}-1debian.testing_amd64.deb",
  "minecrash-#{version}-1-x86_64.pkg.tar.zst",
  'minecrash-linux-x86_64.AppImage',
  'minecrash-windows-x86_64.zip',
  'minecrash-macos-arm64.dmg'
]

run = JSON.parse($stdin.read)
artifacts = run.fetch('artifacts')
names = artifacts.map { |artifact| artifact.fetch('name') }
unless run.fetch('total_count') == expected.size && names.sort == expected.sort
  abort "Expected exactly six packages for #{version}. Missing: #{expected - names}. Extra: #{names - expected}."
end

puts "### Minecrash #{version} candidate at `#{ENV.fetch('GITHUB_SHA')}`"
puts
puts '| Package | Bytes | SHA-256 |'
puts '| --- | ---: | --- |'
artifacts.sort_by { |artifact| artifact.fetch('name') }.each do |artifact|
  name = artifact.fetch('name')
  source = artifact.fetch('workflow_run')
  unless source.fetch('id').to_s == ENV.fetch('GITHUB_RUN_ID') && source.fetch('head_sha') == ENV.fetch('GITHUB_SHA')
    abort "Unexpected source for #{name}"
  end
  bytes = artifact.fetch('size_in_bytes')
  digest = artifact.fetch('digest').to_s
  if artifact.fetch('expired') || !bytes.positive? || !digest.match?(/\Asha256:[0-9a-f]{64}\z/)
    abort "Expired, empty or missing SHA-256 for #{name}"
  end

  puts "| `#{name}` | #{bytes} | `#{digest.delete_prefix('sha256:')}` |"
end
