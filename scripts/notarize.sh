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

account=$(plutil -extract CFBundleIdentifier raw Info.plist)
public=$(.build/Sparkle/bin/generate_keys --account "$account" -p)
if [ -z "$public" ] || [ "$public" != "$(plutil -extract SUPublicEDKey raw Info.plist)" ]; then
    echo "The Sparkle signing key in Keychain does not match this app." >&2
    exit 1
fi
version=$(plutil -extract CFBundleShortVersionString raw Info.plist)
name="Mainframe Sounds.app"
archive="Mainframe-Sounds-$version-macOS.zip"
work=$(mktemp -d .build/release.XXXXXX)
app="$work/$name"
files="$work/files"
mkdir "$files"
if [ -n "${RELEASE_NOTES:-}" ]; then
    cp -X "$RELEASE_NOTES" "$files/${archive%.zip}.md"
fi
sh scripts/package-updater.sh "$app" release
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
ditto -c -k --sequesterRsrc --keepParent "$app" "$files/$archive"
ditto -x -k "$files/$archive" "$work/verify"
verified="$work/verify/$name"
codesign --verify --deep --strict --all-architectures "$verified"
xcrun stapler validate "$verified"
spctl --assess --type execute --verbose "$verified"

sh scripts/appcast.sh "$verified/Contents/Info.plist" "$files" --account "$account"
(cd "$files" && shasum -a 256 "$archive" > "$archive.sha256" && shasum -a 256 --check "$archive.sha256")
mkdir -p dist
mv "$files/$archive" "$files/$archive.sha256" "$files/appcast.xml" dist/
