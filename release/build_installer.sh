#!/bin/bash
set -ex
cd "$(dirname ${BASH_SOURCE[0]})"
. build_common
cd .. # root project dir

if ! command -v makensis >/dev/null
then
    echo "ERROR: makensis (NSIS) is not installed (apt install nsis)" >&2
    exit 1
fi

DIST_DIR="${DIST_DIR:-$WORK_DIR/build-win64/dist}"
OUT_FILE="${OUT_FILE:-$OUTPUT_DIR/DroidDesk-Setup-$VERSION.exe}"
mkdir -p "$(dirname "$OUT_FILE")"

abs_path() {
    case "$1" in
        /*|[A-Za-z]:*) echo "$1" ;;
        *) echo "$PWD/$1" ;;
    esac
}

makensis \
    -DVERSION="$VERSION" \
    -DDIST_DIR="$(abs_path "$DIST_DIR")" \
    -DAPP_DIR="$PWD/app" \
    -DOUT_FILE="$(abs_path "$OUT_FILE")" \
    release/droiddesk-installer.nsi

echo "Generated '$OUT_FILE'"
