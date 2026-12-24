#!/bin/bash
set -euo pipefail

if [[ $# -lt 1 || $# -gt 2 ]]; then
    printf 'Usage: %s <LLVM-MinGW directory> [p7x]\n' "$0" >&2
    exit 64
fi

project="$(cd "$(dirname "$0")/.." && pwd -P)"
mingw="$(cd "$1" && pwd -P)"
build="$project/local/build-ported-wine"
targets=(dlls/shdocvw/all dlls/riched20/all dlls/msftedit/all)
p7x_patch=
case "${2:-ported}" in
    ported) ;;
    p7x)
        build="$project/local/build-p7x-wine"
        p7x_patch="$project/patches/wine-11.23-wintrust-p7x.patch"
        targets+=(dlls/wintrust/all)
        ;;
    *) printf 'Unknown Wine variant: %s\n' "$2" >&2; exit 64 ;;
esac
source="$build/source"
objects="$build/objects"
wine_commit=6a4bd25bb98dd0a840bef4a5ee8e8f4e07f3a987
patch_origin='https://raw.githubusercontent.com/Exon833/Autodesk-Revit-Wine/83d853360f55a067c3e945ee0792ddad254783bc/backend'

test -x "$mingw/bin/clang"
mkdir -p "$build" "$objects"
if [[ ! -d "$source/.git" ]]; then
    git clone --depth 1 --branch wine-11.23 https://github.com/wine-mirror/wine.git "$source"
fi
if [[ "$(git -C "$source" rev-parse HEAD)" != "$wine_commit" ]]; then
    printf 'Unexpected revision in %s\n' "$source" >&2
    exit 65
fi

download_patch() {
    local relative=$1 sha=$2 patch="$build/${1##*/}"
    if [[ ! -f "$patch" ]]; then
        curl --fail --location --retry 2 --output "$patch.partial" "$patch_origin/$relative"
        printf '%s  %s\n' "$sha" "$patch.partial" | shasum -a 256 -c
        mv "$patch.partial" "$patch"
    fi
    printf '%s  %s\n' "$sha" "$patch" | shasum -a 256 -c
}

download_patch winebuild/shell-url-parsing.patch 46d146ef119d31468776e41c0bf331b9a5f09373d85daedb48b4b31ce93bc4d1
download_patch richeditfix/riched20-tom.patch ffc366f6943ddb70516dd719ca544de96720b1b2a5e4382fe1a295825b8bfd82
download_patch richeditfix/riched20-cell-top.patch db267b94a8e353acabc3e9d29784acb6b9bafa79766787a8ebefcb13f5361e2e

stamp="$build/source.diff.sha256"
source_digest() {
    git -C "$source" diff --binary HEAD | shasum -a 256 | cut -d " " -f 1
}
if [[ -f "$stamp" ]]; then
    if [[ "$(source_digest)" != "$(cat "$stamp")" ]]; then
        printf 'The previously patched source changed: %s\n' "$source" >&2
        exit 65
    fi
else
    git -C "$source" diff --quiet HEAD
    for patch in shell-url-parsing.patch riched20-tom.patch riched20-cell-top.patch; do
        git -C "$source" apply "$build/$patch"
    done
    if [[ -n "$p7x_patch" ]]; then
        git -C "$source" apply --intent-to-add "$p7x_patch"
    fi
    source_digest > "$stamp"
fi

export SDKROOT="$(xcrun --sdk macosx --show-sdk-path)"
export CC="/usr/bin/clang -arch x86_64"
export CXX="/usr/bin/clang++ -arch x86_64"
export CFLAGS="-isysroot $SDKROOT -mmacosx-version-min=14.0"
export LDFLAGS="-isysroot $SDKROOT"
export ac_cv_func_pipe2=no
cd "$objects"
if [[ ! -f Makefile ]]; then
    arch -x86_64 /bin/bash "$source/configure" --enable-win64 --enable-archs=i386,x86_64 \
        --with-mingw="$mingw/bin/clang" --without-x --without-wayland \
        --without-vulkan --without-freetype --without-gnutls --without-gstreamer --without-ffmpeg \
        --without-sdl --without-opencl --without-pcap --without-cups --without-krb5 \
        --without-gssapi --without-dbus --without-gettext --disable-winebth_sys
fi
arch -x86_64 /usr/bin/make -j"${REVITMAC_BUILD_JOBS:-6}" \
    "${targets[@]}"
printf '%s\n' "$objects"
