#!/bin/sh
set -eu
umask 077
work=$(mktemp -d "${TMPDIR:-/tmp}/mainframe-feed.XXXXXX")
trap 'rm -rf "$work"' EXIT

app="$work/Mainframe Sounds.app"
plist="$app/Contents/Info.plist"
sh scripts/package-updater.sh "$app"
swift - "$work/key" "$plist" <<'SWIFT'
import CryptoKit
import Foundation
let key = Curve25519.Signing.PrivateKey()
try key.rawRepresentation.base64EncodedData().write(to: URL(fileURLWithPath: CommandLine.arguments[1]))
let url = URL(fileURLWithPath: CommandLine.arguments[2])
var plist = try PropertyListSerialization.propertyList(from: Data(contentsOf: url), format: nil) as! [String:Any]
plist["SUPublicEDKey"] = key.publicKey.rawRepresentation.base64EncodedString()
plist["CFBundleIdentifier"] = "local.machinenoise.updater-test"
try PropertyListSerialization.data(fromPropertyList: plist, format: .xml, options: 0).write(to: url)
SWIFT
codesign --force --sign - "$app"
codesign --verify --deep --strict --all-architectures "$app"

files="$work/files"
mkdir "$files"
version=$(plutil -extract CFBundleShortVersionString raw "$plist")
zip="$files/Mainframe-Sounds-$version-macOS.zip"
ditto -c -k --sequesterRsrc --keepParent "$app" "$zip"
echo 'Local **release notes**' > "${zip%.zip}.md"

check_feed() {
    sh scripts/appcast.sh "$plist" "$files" --ed-key-file "$work/key"
}

check_feed
grep -q 'Local \*\*release notes\*\*' "$files/appcast.xml"
cp "$zip" "$work/original.zip"
printf 'X' | dd of="$zip" bs=1 count=1 conv=notrunc 2>/dev/null
if check_feed >/dev/null 2>&1; then
    echo "Accepted modified ZIP" >&2
    exit 1
fi
mv "$work/original.zip" "$zip"
check_feed
sed -i '' 's/Local /Other /' "$files/appcast.xml"
if check_feed >/dev/null 2>&1; then
    echo "Accepted modified feed" >&2
    exit 1
fi
echo "Rejected modified ZIP and feed"
rm "$files/appcast.xml" "${zip%.zip}.md"
check_feed
plutil -replace CFBundleVersion -string 0 "$plist"
if check_feed >/dev/null 2>&1; then
    echo "Accepted mismatched build" >&2
    exit 1
fi
echo "Verified release without notes and rejected a different build"
