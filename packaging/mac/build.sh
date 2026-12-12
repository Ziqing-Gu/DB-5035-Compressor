#!/bin/bash
# Combine verified native CI products without recompiling either architecture.
set -euo pipefail
name="DB-5035 Qing Compressor"
version=1.2.8
work=$(mktemp -d)
prefix="DB-5035-Qing-Compressor-$version-macOS"
unpack() {
  local folder="inputs/$prefix-$1"
  local zip="$folder/$prefix-$1.zip"
  local meta="$folder/validation.json"
  test "$(plutil -extract commit raw "$meta")" = "$SOURCE_SHA"
  test "$(plutil -extract version raw "$meta")" = "$version"
  test "$(shasum -a 256 "$zip" | awk '{print $1}')" = "$(plutil -extract sha256 raw "$meta")"
  ditto -x -k "$zip" "$work/$2"
  codesign --verify --deep --strict "$work/$2/$name.$3"
}
unpack Apple-Silicon-VST3 vst3 vst3
unpack Intel-x86_64-VST3 intel vst3
unpack Universal-2-AU au component

bin="$name.vst3/Contents/MacOS/$name"
lipo -create "$work/vst3/$bin" "$work/intel/$bin" -output "$work/fat"
install -m 755 "$work/fat" "$work/vst3/$bin"
codesign --force --sign - --timestamp=none "$work/vst3/$name.vst3"

component() {
  local root="$work/$1"
  local bundle="$root/$name.$2"
  local opts="$work/$1.plist"
  codesign --verify --deep --strict "$bundle"
  lipo -verify_arch arm64 x86_64 "$bundle/Contents/MacOS/$name"
  test "$(plutil -extract CFBundleShortVersionString raw "$bundle/Contents/Info.plist")" = "$version"
  pkgbuild --analyze --root "$root" "$opts"
  /usr/libexec/PlistBuddy -c "Set :0:BundleIsRelocatable false" -c "Set :0:BundleOverwriteAction upgrade" "$opts"
  pkgbuild --root "$root" --component-plist "$opts" --install-location "/Library/Audio/Plug-Ins/$3" \
    --identifier "com.qingaudio.db5035.$1" --version "$version" "$work/$1.pkg"
}
component vst3 vst3 VST3
component au component Components
productbuild --distribution packaging/mac/Distribution.xml --package-path "$work" "$prefix.pkg"
