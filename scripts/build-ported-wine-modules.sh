#!/bin/bash
set -euo pipefail

if [[ $# -lt 1 || $# -gt 2 ]]; then
    printf 'Usage: %s <LLVM-MinGW directory> [p7x|native]\n' "$0" >&2
    exit 64
fi

project="$(cd "$(dirname "$0")/.." && pwd -P)"
mingw="$(cd "$1" && pwd -P)"
build="$project/local/build-ported-wine"
targets=(dlls/shdocvw/all dlls/riched20/all dlls/msftedit/all)
p7x_patch=
native_patch=
msxml_patch=
dxmt_patch=
window_order_patch=
dialog_dpi_patch=
case "${2:-ported}" in
    ported) ;;
    p7x)
        build="$project/local/build-p7x-wine"
        p7x_patch="$project/patches/wine-11.23-wintrust-p7x.patch"
        targets+=(dlls/wintrust/all)
        ;;
    native)
        build="$project/local/build-native-wine"
        p7x_patch="$project/patches/wine-11.23-wintrust-p7x.patch"
        native_patch="$project/patches/wine-11.23-app-hives-and-scm.patch"
        msxml_patch="$project/patches/wine-11.23-msxml-utf8.patch"
        dxmt_patch="$project/patches/wine-11.23-dxmt-window.patch"
        window_order_patch="$project/patches/wine-11.23-window-z-order.patch"
        dialog_dpi_patch="$project/patches/wine-11.23-dialog-control-dpi.patch"
        hivex_include="${REVITMAC_HIVEX_INCLUDE:?Set the directory containing hivex.h from hivex 1.3.26}"
        hivex_library="${REVITMAC_HIVEX_STATIC:?Set the absolute path to libhivex.a from hivex 1.3.26}"
        native_headers="${REVITMAC_NATIVE_HEADERS:?Set the include directory containing gnutls and freetype2}"
        test -f "$hivex_include/hivex.h"
        test -f "$hivex_library"
        test -f "$native_headers/gnutls/gnutls.h"
        test -f "$native_headers/freetype2/ft2build.h"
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
    if [[ -n "$native_patch" ]]; then
        git -C "$source" apply "$native_patch"
    fi
    source_digest > "$stamp"
fi

for patch in "$msxml_patch" "$dxmt_patch" "$window_order_patch" "$dialog_dpi_patch"; do
    if [[ -n "$patch" ]] && ! git -C "$source" apply --reverse --check "$patch" 2>/dev/null; then
        git -C "$source" apply "$patch"
        source_digest > "$stamp"
    fi
done

export SDKROOT="$(xcrun --sdk macosx --show-sdk-path)"
export CC="/usr/bin/clang -arch x86_64"
export CXX="/usr/bin/clang++ -arch x86_64"
export CFLAGS="-isysroot $SDKROOT -mmacosx-version-min=14.0"
export LDFLAGS="-isysroot $SDKROOT"
export ac_cv_func_pipe2=no
cd "$objects"
if [[ ! -f Makefile ]]; then
    configure_flags=(--enable-win64 --enable-archs=i386,x86_64 --with-mingw="$mingw/bin/clang"
        --without-x --without-wayland --without-vulkan --without-freetype --without-gnutls
        --without-gstreamer --without-ffmpeg --without-sdl --without-opencl --without-pcap
        --without-cups --without-krb5 --without-gssapi --without-dbus --without-gettext
        --disable-winebth_sys)
    if [[ -n "$native_patch" ]]; then configure_flags+=(--prefix="$build/runtime"); fi
    arch -x86_64 /bin/bash "$source/configure" "${configure_flags[@]}"
fi
jobs="${REVITMAC_BUILD_JOBS:-6}"
if [[ -z "$native_patch" ]]; then
    arch -x86_64 /usr/bin/make -j"$jobs" "${targets[@]}"
    printf '%s\n' "$objects"
    exit 0
fi

arch -x86_64 /usr/bin/make -j"$jobs" -W "$source/server/registry.c" server/all \
    "CFLAGS=$CFLAGS -DHAVE_HIVEX -I\"$hivex_include\"" \
    "LDFLAGS=$LDFLAGS \"$hivex_library\" -liconv"
arch -x86_64 /usr/bin/make -j"$jobs" install

font_tls_defines="-DHAVE_FT2BUILD_H -DSONAME_LIBFREETYPE='\"libfreetype.dylib\"' -DSONAME_LIBGNUTLS='\"libgnutls.dylib\"'"
arch -x86_64 /usr/bin/make -j"$jobs" \
    -W "$source/dlls/win32u/freetype.c" -W "$source/dlls/dwrite/freetype.c" \
    -W "$source/dlls/secur32/schannel_gnutls.c" \
    "CFLAGS=$CFLAGS -I\"$native_headers\" -I\"$native_headers/freetype2\" $font_tls_defines" \
    dlls/win32u/win32u.so dlls/dwrite/dwrite.so dlls/secur32/secur32.so
for module in win32u dwrite secur32; do
    cp "dlls/$module/$module.so" "$build/runtime/lib/wine/x86_64-unix/$module.so"
done
printf '%s\n' "$build/runtime"
