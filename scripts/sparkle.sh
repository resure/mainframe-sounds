#!/bin/sh
set -eu

version=2.11.2
sha256=5bf1bedbee125ed4de7fa2499969976ba5bd8e2a5bd0c2e3a6ad8757178ac528
cache=.build/updater-deps
archive="Sparkle-$version.tar.xz"
mkdir -p "$cache"
if [ ! -f "$cache/$archive" ]; then
    gh release download "$version" --repo sparkle-project/Sparkle --pattern "$archive" --dir "$cache"
fi
printf '%s  %s\n' "$sha256" "$cache/$archive" | shasum -a 256 --check
dir="$cache/Sparkle-$version"
mkdir -p "$dir"
tar -xf "$cache/$archive" -C "$dir" ./Sparkle.framework ./LICENSE ./bin/sign_update ./bin/generate_appcast ./bin/generate_keys
test -x "$dir/Sparkle.framework/Sparkle"
test -x "$dir/bin/generate_appcast"
touch "$dir/.ready"
ln -sfn "updater-deps/${dir##*/}" .build/Sparkle
