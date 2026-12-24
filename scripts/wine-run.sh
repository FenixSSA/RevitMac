#!/bin/bash
set -euo pipefail

if [[ $# -lt 2 ]]; then
    printf 'Usage: %s highball|highball-dxmt|staging|staging-ported|staging-p7x|revitmac-native <wine argument> [...]\n' "$0" >&2
    exit 64
fi

project="$(cd "$(dirname "$0")/.." && pwd -P)"
runtime=$1
shift

case "$runtime" in
    highball|highball-dxmt)
        engine="$HOME/Library/Application Support/Highball/engines/x64-crossover26.3-r29"
        wine="$engine/engine/bin/wine"
        export WINEPREFIX="$project/local/prefixes/highball-crossover-2027"
        export DYLD_FALLBACK_FRAMEWORK_PATH="$engine/frameworks"
        export DYLD_FALLBACK_LIBRARY_PATH="$engine/frameworks:$engine/frameworks/GStreamer.framework/Versions/1.0/lib"
        export GST_PLUGIN_PATH="$engine/frameworks/GStreamer.framework/Versions/1.0/lib/gstreamer-1.0"
        if [[ "$runtime" == highball-dxmt ]]; then
            renderer="$engine/renderers/dxmt/wine"
            if [[ ! -f "$renderer/x86_64-windows/d3d11.dll" ]]; then
                printf 'DXMT overlay is missing: %s\n' "$renderer" >&2
                exit 69
            fi
            export WINEDLLPATH_PREPEND="$renderer"
            export DXMT_ALLOW_CROSS_PROCESS_SWAPCHAIN=1
        fi
        ;;
    staging)
        wine="${REVITMAC_STAGING_WINE:-$project/local/runtimes/Wine Staging.app/Contents/Resources/wine/bin/wine}"
        export WINEPREFIX="$project/local/prefixes/staging-11.23-2027"
        ;;
    staging-ported)
        wine="$project/local/runtimes/Wine Staging RevitMac.app/Contents/Resources/wine/bin/wine"
        export WINEPREFIX="$project/local/prefixes/staging-11.23-ported-2027"
        ;;
    staging-p7x)
        wine="$project/local/runtimes/Wine Staging RevitMac P7X.app/Contents/Resources/wine/bin/wine"
        export WINEPREFIX="$project/local/prefixes/staging-11.23-p7x-2027"
        ;;
    revitmac-native)
        wine="${REVITMAC_NATIVE_WINE:-$project/local/build-native-wine/runtime/bin/wine}"
        prefix_name="${REVITMAC_NATIVE_PREFIX:-wine-11.23-revitmac-2027}"
        case "$prefix_name" in
            .|..|*[!A-Za-z0-9._-]*)
                printf 'REVITMAC_NATIVE_PREFIX must be a directory name within local/prefixes.\n' >&2
                exit 64
                ;;
        esac
        export WINEPREFIX="$project/local/prefixes/$prefix_name"
        if [[ -L "$WINEPREFIX" ]]; then
            printf 'The native Wine prefix must be a directory rather than a symlink.\n' >&2
            exit 64
        fi
        export WINESERVER="${wine%/*}/wineserver"
        export DYLD_FALLBACK_LIBRARY_PATH="$project/local/runtimes/Wine Staging.app/Contents/Resources/wine/lib"
        export XDG_CACHE_HOME="$project/local/work/cache"
        ;;
    *)
        printf 'Unknown Wine runtime: %s\n' "$runtime" >&2
        exit 64
        ;;
esac

if [[ "$wine" != /* || ! -x "$wine" ]]; then
    printf 'Wine binary is missing or not executable: %s\n' "$wine" >&2
    exit 69
fi

mkdir -p "$project/local/prefixes"
export WINEMSYNC=0 WINEESYNC=0
export WINEDEBUG="${WINEDEBUG:-fixme-all}"
exec "$wine" "$@"
