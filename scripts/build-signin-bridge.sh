#!/bin/bash
set -euo pipefail

project="$(cd "$(dirname "$0")/.." && pwd -P)"
runtime="${1:-staging-ported}"
case "$runtime" in
    staging|staging-ported|staging-p7x|revitmac-native|highball|highball-dxmt) ;;
    *) printf 'Usage: %s [staging|staging-ported|staging-p7x|revitmac-native|highball|highball-dxmt]\n' "$0" >&2; exit 64 ;;
esac

prefix_name="${REVITMAC_NATIVE_PREFIX:-}"
if [[ "$runtime" == revitmac-native && -n "$prefix_name" ]]; then
    case "$prefix_name" in
        .|..|*[!A-Za-z0-9._-]*)
            printf 'REVITMAC_NATIVE_PREFIX must be a directory name within local/prefixes.\n' >&2
            exit 64
            ;;
    esac
fi

app="$project/local/RevitMac Sign-In.app"
if [[ -e "$app" ]]; then
    printf 'Move the existing application before rebuilding it: %s\n' "$app" >&2
    exit 73
fi

mkdir -p "$project/local"
stage="$(mktemp -d "$project/local/signin-build.XXXXXX")"
trap 'rm -rf -- "$stage"' EXIT
contents="$stage/Contents"
mkdir -p "$contents/MacOS"

cp "$project/macos/signin/Info.plist" "$contents/Info.plist"
/usr/libexec/PlistBuddy -c "Set :RevitMacWineRuntime $runtime" "$contents/Info.plist"
if [[ "$runtime" == revitmac-native && -n "$prefix_name" ]]; then
    /usr/libexec/PlistBuddy -c "Add :RevitMacWinePrefix string $prefix_name" "$contents/Info.plist"
fi
/usr/bin/clang -O2 -Wall -Wextra -Werror -fobjc-arc -framework AppKit -framework Carbon \
    "$project/macos/signin/SignInBridge.m" -o "$contents/MacOS/RevitMacSignIn"
/usr/bin/codesign --force --sign - "$stage"
mv "$stage" "$app"
/usr/bin/codesign --verify "$app"
printf '%s\n' "$app"
