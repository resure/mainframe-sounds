#!/bin/sh
set -eu

app=${1:?Specify the app bundle to build}
case "${2:-local}" in
    local) set -- --sign - ;;
    release) set -- --options runtime --timestamp --sign "${APPLE_SIGNING_IDENTITY:?Set the Developer ID Application identity}" ;;
    *) exit 2 ;;
esac

contents="$app/Contents"
framework="$contents/Frameworks/Sparkle.framework"
mkdir -p "$contents/MacOS" "$contents/Resources" "$framework"
cp -X Info.plist "$contents/"
cp -X .build/Mainframe.icns "$contents/Resources/"
cp -X .build/Sparkle/LICENSE "$contents/Resources/Sparkle-LICENSE.txt"
cp -X .build/MainframeSounds-updater "$contents/MacOS/MainframeSounds"
rsync -a --delete-excluded --exclude Headers --exclude PrivateHeaders --exclude Modules \
    --exclude XPCServices --exclude _CodeSignature .build/Sparkle/Sparkle.framework/ "$framework/"

for executable in "$contents/MacOS/MainframeSounds" "$framework/Sparkle" \
    "$framework/Autoupdate" "$framework/Updater.app/Contents/MacOS/Updater"; do
    for arch in arm64 x86_64; do
        lipo "$executable" -verify_arch "$arch"
    done
done
if otool -L "$contents/MacOS/MainframeSounds" | grep -q Sparkle.framework; then
    echo "Sparkle must load conditionally to support macOS 11." >&2
    exit 1
fi
for target in "$framework/Versions/Current/Autoupdate" "$framework/Versions/Current/Updater.app" "$framework" "$app"; do
    codesign --force "$@" "$target"
done
codesign --verify --deep --strict --all-architectures "$app"
