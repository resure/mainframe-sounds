#!/bin/sh
set -eu

: "${APPLE_SIGNING_IDENTITY:?Set the Developer ID Application identity}"
: "${APPLE_API_KEY_PATH:?Set the path to the App Store Connect key}"
: "${APPLE_API_KEY:?Set the App Store Connect key ID}"
: "${APPLE_API_ISSUER:?Set the team issuer ID}"

notary() {
    xcrun notarytool "$@" --key "$APPLE_API_KEY_PATH" --key-id "$APPLE_API_KEY" \
        --issuer "$APPLE_API_ISSUER" --output-format json
}

version=$(plutil -extract CFBundleShortVersionString raw Info.plist)
name="Mainframe Sounds.app"
archive="Mainframe-Sounds-$version-macOS.zip"
work=$(mktemp -d .build/release.XXXXXX)
app="$work/$name"
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources"
cp -X Info.plist "$app/Contents/"
cp -X .build/Mainframe.icns "$app/Contents/Resources/"
cp -X .build/MainframeSounds "$app/Contents/MacOS/"
for arch in arm64 x86_64; do
    lipo "$app/Contents/MacOS/MainframeSounds" -verify_arch "$arch"
done
codesign --force --options runtime --timestamp --sign "$APPLE_SIGNING_IDENTITY" "$app"
codesign --verify --strict "$app"
ditto -c -k --sequesterRsrc --keepParent "$app" "$work/upload.zip"

notary submit "$work/upload.zip" > "$work/submission.json"
id=$(plutil -extract id raw "$work/submission.json")
echo "Waiting for Apple to notarize $id ($work)"
notary wait "$id" > "$work/result.json"
if [ "$(plutil -extract status raw "$work/result.json")" != Accepted ]; then
    notary log "$id" > "$work/log.json"
    echo "Notarization failed. See $work/log.json" >&2
    exit 1
fi

xcrun stapler staple "$app"
ditto -c -k --sequesterRsrc --keepParent "$app" "$work/$archive"
ditto -x -k "$work/$archive" "$work/verify"
verified="$work/verify/$name"
codesign --verify --deep --strict "$verified"
xcrun stapler validate "$verified"
spctl --assess --type execute --verbose "$verified"

mkdir -p dist
mv "$work/$archive" dist/
cd dist
shasum -a 256 "$archive" > "$archive.sha256"
shasum -a 256 --check "$archive.sha256"
