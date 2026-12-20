#!/bin/bash
# Runs only in a disposable hosted CI machine, never on a user's Mac.
set -euo pipefail
[[ "$GITHUB_ACTIONS" = true && "$DB_RUNNER" = github-hosted ]]
pkg="$PWD/DB-5035-Qing-Compressor-1.3.2-macOS.pkg"
base="/Library/Audio/Plug-Ins"
name="DB-5035 Qing Compressor"
vst="$base/VST3/$name.vst3"
au="$base/Components/$name.component"
[[ ! -e "$vst" && ! -e "$au" ]]
installer -showChoiceChangesXML -pkg "$pkg" -target / > choices.plist
plutil -p choices.plist
check() {
  codesign --verify --deep --strict "$1"
  lipo "$1/Contents/MacOS/$name" -verify_arch arm64 x86_64
  test "$(plutil -extract CFBundleShortVersionString raw "$1/Contents/Info.plist")" = 1.3.2
  shasum -a 256 "$1/Contents/MacOS/$name"
}
only() {
  local file="$RUNNER_TEMP/only-$1.plist"
  plutil -create xml1 "$file"
  plutil -insert selections -json '[{"choiceIdentifier":"vst3","choiceAttribute":"selected","attributeSetting":'$2'},{"choiceIdentifier":"au","choiceAttribute":"selected","attributeSetting":'$3'}]' "$file"
  plutil -extract selections xml1 -o "$file.xml" "$file"
  sudo installer -verboseR -pkg "$pkg" -applyChoiceChangesXML "$file.xml" -target / | tee "install-$1.log"
}
only vst3 1 0
check "$vst"
test ! -e "$au"
sudo mv "$vst" "$RUNNER_TEMP/first.vst3"
only au 0 1
check "$au"
test ! -e "$vst"
inode=$(stat -f %i "$au/Contents/MacOS/$name")
only preserve-au 1 0
check "$vst"
test "$(stat -f %i "$au/Contents/MacOS/$name")" = "$inode"
sudo mv "$vst" "$RUNNER_TEMP/second.vst3"
sudo mv "$au" "$RUNNER_TEMP/first.component"
sudo installer -verboseR -pkg "$pkg" -target / | tee install-both.log
check "$vst"
check "$au"
echo 'Verified VST3 only, AU only, preserved deselected AU and default both.'
