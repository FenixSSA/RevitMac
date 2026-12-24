#!/bin/bash
set -euo pipefail

if [[ $# -ne 2 ]]; then
    printf 'Usage: %s staging|staging-ported|staging-p7x|highball <extracted Autodesk media directory>\n' "$0" >&2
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
exec "$project/scripts/wine-run.sh" "$runtime" "$media/Setup.exe" -q
