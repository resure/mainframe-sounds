#!/bin/sh
set -eu

plist=$1
files=$2
shift 2
bin=.build/Sparkle/bin
feed="$files/appcast.xml"

property() {
    plutil -extract "$1" raw "$plist"
}

field() {
    xmllint --nonet --xpath "string(/rss/channel/$1)" "$feed"
}

expect() {
    if [ "$2" != "$3" ]; then
        echo "Unexpected $1 in update feed." >&2
        exit 1
    fi
}

version=$(property CFBundleShortVersionString)
archive="Mainframe-Sounds-$version-macOS.zip"
releases=$(property MSReleasesURL)
prefix="$releases/download/v$version/"
expect "feed address" "$(property SUFeedURL)" "$releases/latest/download/appcast.xml"

if [ ! -f "$feed" ]; then
    "$bin/generate_appcast" "$@" --embed-release-notes --maximum-deltas 0 \
        --download-url-prefix "$prefix" --link "$releases/tag/v$version" "$files"
fi

"$bin/sign_update" "$@" --verify "$feed"
expect "item count" "$(xmllint --nonet --xpath 'count(/rss/channel/item/enclosure)' "$feed")" 1
expect "app identifier" "$(field '*[local-name()="bundleIdentifier"]')" "$(property CFBundleIdentifier)"
expect "build" "$(field 'item/*[local-name()="version"]')" "$(property CFBundleVersion)"
expect "version" "$(field 'item/*[local-name()="shortVersionString"]')" "$version"
expect "minimum OS" "$(field 'item/*[local-name()="minimumSystemVersion"]')" "$(property LSMinimumSystemVersion)"
expect "release link" "$(field item/link)" "$releases/tag/v$version"
expect "download URL" "$(field item/enclosure/@url)" "$prefix$archive"
expect "download size" "$(field item/enclosure/@length)" "$(stat -f%z "$files/$archive")"
signature=$(field 'item/enclosure/@*[local-name()="edSignature"]')
test -n "$signature"
"$bin/sign_update" "$@" --verify "$files/$archive" "$signature"
echo "Verified signed appcast and $archive"
