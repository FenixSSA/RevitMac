#!/bin/bash
set -euo pipefail

if [[ $# -ne 1 ]]; then
    printf 'Usage: %s <Wine build directory>\n' "$0" >&2
    exit 64
fi

project="$(cd "$(dirname "$0")/.." && pwd -P)"
build="$(cd "$1" && pwd -P)"
runtimes="$project/local/runtimes"
original="$runtimes/Wine Staging.app"
ported="$runtimes/Wine Staging RevitMac.app"

if [[ -e "$ported" ]]; then
    printf 'Move the existing experimental runtime before preparing another: %s\n' "$ported" >&2
    exit 73
fi

wine="$original/Contents/Resources/wine/bin/wine"
version="$("$wine" --version)"
if [[ "$version" != 'wine-11.23 (Staging)' ]]; then
    printf 'Expected Gcenx Wine Staging 11.23, got: %s\n' "$version" >&2
    exit 69
fi

modules=(shdocvw riched20 msftedit)
for architecture in i386 x86_64; do
    for module in "${modules[@]}"; do
        test -f "$build/dlls/$module/$architecture-windows/$module.dll"
    done
done

temporary="$(mktemp -d "$runtimes/ported-build.XXXXXX")"
trap 'rm -rf -- "$temporary"' EXIT
staged="$temporary/Wine Staging RevitMac.app"
cp -cRp "$original" "$staged"
for architecture in i386 x86_64; do
    for module in "${modules[@]}"; do
        cp "$build/dlls/$module/$architecture-windows/$module.dll" \
            "$staged/Contents/Resources/wine/lib/wine/$architecture-windows/$module.dll"
    done
done

mv "$staged" "$ported"
printf '%s\n' "$ported"
