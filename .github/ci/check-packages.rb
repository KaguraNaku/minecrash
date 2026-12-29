# frozen_string_literal: true

require 'json'

version = File.read('packaging/version').strip
abort 'Expected a numeric major.minor.patch version' unless version.match?(/\A\d+\.\d+\.\d+\z/)
if ENV['GITHUB_REF_TYPE'] == 'tag' && ENV.fetch('GITHUB_REF_NAME') != "v#{version}"
  abort 'The selected tag does not match packaging/version'
end

expected = %w[minecrash minecrash-ext].flat_map do |package|
  [
    "#{package}_#{version}-2ubuntu26.04_amd64.deb",
    "#{package}_#{version}-2debian13_amd64.deb",
    "#{package}_#{version}-2debian.testing_amd64.deb",
    "#{package}-#{version}-2-x86_64.pkg.tar.zst"
  ]
end
expected.concat(%w[
  minecrash-linux-x86_64.AppImage
  minecrash-ext-linux-x86_64.tar.gz
  minecrash-windows-x86_64.zip
  minecrash-ext-windows-x86_64.zip
  minecrash-macos-arm64.dmg
  minecrash-ext-macos-arm64.zip
])

run = JSON.parse($stdin.read)
artifacts = run.fetch('artifacts')
names = artifacts.map { |artifact| artifact.fetch('name') }
unless run.fetch('total_count') == expected.size && names.sort == expected.sort
  abort "Expected #{expected.size} packages for #{version}. Missing: #{expected - names}. Extra: #{names - expected}."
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
