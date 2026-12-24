#!/bin/bash
set -euo pipefail

if [[ $# -lt 2 ]]; then
    printf 'Usage: %s highball|staging <wine argument> [...]\n' "$0" >&2
    exit 64
fi

project="$(cd "$(dirname "$0")/.." && pwd -P)"
runtime=$1
shift

case "$runtime" in
    highball)
        engine="$HOME/Library/Application Support/Highball/engines/x64-crossover26.3-r29"
        wine="$engine/engine/bin/wine"
        export WINEPREFIX="$project/local/prefixes/highball-crossover-2027"
        export DYLD_FALLBACK_FRAMEWORK_PATH="$engine/frameworks"
        export DYLD_FALLBACK_LIBRARY_PATH="$engine/frameworks:$engine/frameworks/GStreamer.framework/Versions/1.0/lib"
        export GST_PLUGIN_PATH="$engine/frameworks/GStreamer.framework/Versions/1.0/lib/gstreamer-1.0"
        ;;
    staging)
        : "${REVITMAC_STAGING_WINE:?Set REVITMAC_STAGING_WINE to the absolute path of the Gcenx Wine Staging 11.23 binary}"
        wine="$REVITMAC_STAGING_WINE"
        export WINEPREFIX="$project/local/prefixes/staging-11.23-2027"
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
