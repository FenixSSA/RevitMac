#!/bin/bash
set -euo pipefail

if [[ $# -lt 2 || $# -gt 3 || ( $# -eq 3 && "$3" != --noupdate ) ]]; then
    printf 'Usage: %s staging|staging-ported|staging-p7x|revitmac-native|highball <extracted Autodesk media directory> [--noupdate]\n' "$0" >&2
    exit 64
fi

runtime=$1
project="$(cd "$(dirname "$0")/.." && pwd -P)"
media="$(cd "$2" && pwd -P)"

if [[ ! -f "$media/Setup.exe" || ! -f "$media/setup.xml" || ! -f "$media/ODIS/odis.bs.win/AdHttpLib.dll" || ! -f "$media/ODIS/odis.bs.wx/wxmsw331u_core_vc_x64_custom.dll" ]]; then
    printf 'The extracted Revit 2027 media is incomplete: %s\n' "$media" >&2
    exit 66
fi

windows_media="Z:${media//\//\\}"
export WINEPATH="$windows_media\\ODIS\\odis.bs.wx;$windows_media\\ODIS\\odis.bs.win"
cd "$media"
flags=(-q)
if [[ $# -eq 3 ]]; then flags+=("$3"); fi
exec "$project/scripts/wine-run.sh" "$runtime" "$media/Setup.exe" "${flags[@]}"
