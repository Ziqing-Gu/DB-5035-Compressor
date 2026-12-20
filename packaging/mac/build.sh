#!/bin/bash
# Combine verified native CI products without recompiling either architecture.
set -euo pipefail
name="DB-5035 Qing Compressor"
version=1.3.2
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
if [[ "${REUSE_NATIVE:-false}" = true ]]; then
  native_commit=bb96c5503223beeb88f6c761529d407847870917
  root=source-vst3-aax-projucer-ui-fixes-20260614-194248/vst3-juce
  # Do not substitute binaries if any product/build inputs differ.
  git diff --exit-code "$native_commit" "$SOURCE_SHA" -- "$root" "$root/../clap-juce-extensions" ":(exclude)$root/tests"
  native() {
    local folder="verified/DB5035-$version-test-$1"
    local zip="$folder/DB5035-$version-$1.vst3.zip"
    local bundle="$work/$2/$name.vst3"
    test "$(cat "$folder/source-commit.txt")" = "$native_commit"
    test "$(shasum -a 256 "$zip" | awk '{print $1}')" = "$3"
    grep -q '5706 processor runtime checks' "$folder/processor.log"
    grep -q 'PASS QI measured/frozen' "$folder/interop.log"
    ditto -x -k "$zip" "$work/$2"
    codesign --verify --deep --strict "$bundle"
    test "$(lipo -archs "$bundle/Contents/MacOS/$name")" = "$1"
    test "$(plutil -extract CFBundleShortVersionString raw "$bundle/Contents/Info.plist")" = "$version"
    for f in agent-guide.json db5035_agent.py; do
      cmp "$root/scripts/$f" "$bundle/Contents/Resources/$f"
    done
    shasum -a 256 "$zip" "$bundle/Contents/MacOS/$name"
  }
  native arm64 vst3 fd91bb355efc7476e8fc943740d512f6f13288a7a6ab201a417ae0bc18087261
  native x86_64 intel f04becb2997dcae0763193ffbc72bd41fed42436c042bdbbc316bdcd78958d36
else
  unpack Apple-Silicon-VST3 vst3 vst3
  unpack Intel-x86_64-VST3 intel vst3
fi
unpack Universal-2-AU au component

bin="$name.vst3/Contents/MacOS/$name"
lipo -create "$work/vst3/$bin" "$work/intel/$bin" -output "$work/fat"
install -m 755 "$work/fat" "$work/vst3/$bin"
codesign --force --sign - --timestamp=none "$work/vst3/$name.vst3"

component() {
  local root="$work/$1"
  local bundle="$root/$name.$2"
  local opts="$work/$1.plist"
  test -s "$bundle/Contents/Resources/agent-guide.json"
  test -s "$bundle/Contents/Resources/db5035_agent.py"
  codesign --verify --deep --strict "$bundle"
  lipo "$bundle/Contents/MacOS/$name" -verify_arch arm64 x86_64
  test "$(plutil -extract CFBundleShortVersionString raw "$bundle/Contents/Info.plist")" = "$version"
  # VST3 is not always discovered as a bundle by pkgbuild --analyze.
  # Each payload contains exactly one known plug-in. Never relocate a user copy.
  /usr/libexec/PlistBuddy -c 'Clear array' -c 'Add :0 dict' \
    -c "Add :0:RootRelativeBundlePath string $name.$2" \
    -c 'Add :0:BundleIsRelocatable bool false' \
    -c 'Add :0:BundleIsVersionChecked bool true' \
    -c 'Add :0:BundleHasStrictIdentifier bool true' \
    -c 'Add :0:BundleOverwriteAction string upgrade' "$opts"
  plutil -lint "$opts"
  pkgbuild --root "$root" --component-plist "$opts" --install-location "/Library/Audio/Plug-Ins/$3" \
    --identifier "com.qingaudio.db5035.$1" --version "$version" "$work/$1.pkg"
}
component vst3 vst3 VST3
component au component Components
productbuild --distribution packaging/mac/Distribution.xml --package-path "$work" "$prefix.pkg"
