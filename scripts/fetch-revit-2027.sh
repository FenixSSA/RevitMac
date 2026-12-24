#!/bin/bash
set -euo pipefail

project="$(cd "$(dirname "$0")/.." && pwd -P)"
downloads="$project/local/downloads"
mkdir -p "$downloads"

cdn='https://efulfillment.autodesk.com/NetSWDLD/ODIS/prd/2027/RVT/8CA3AC7D-FAD3-34CE-B228-4EE1B50E2D3E/SFX'

fetch() {
    local file="$downloads/$1"
    local checksum=$2
    if [[ ! -f "$file" ]]; then
        curl --fail --location --retry 3 --connect-timeout 30 \
            --continue-at - --output "$file.partial" "$cdn/$1"
        printf '%s  %s\n' "$checksum" "$file.partial" | shasum -a 256 -c
        mv "$file.partial" "$file"
    else
        printf '%s  %s\n' "$checksum" "$file" | shasum -a 256 -c
    fi
}

fetch RVT_2027_NA_win_db_001_002.exe 0ecb8fdd115084cbe3705dd88ae50cc682794ee2bea82e237acde05f64525cf9
fetch RVT_2027_NA_win_db_002_002.7z 68340ad12fe25d4077c50c2eba42ecb42120db6e6044a91903f36b7b36cd5122
