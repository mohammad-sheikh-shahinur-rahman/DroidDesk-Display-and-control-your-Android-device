#!/bin/bash
# Sign DroidDesk Windows executables with an Authenticode certificate.
#
# Requirements:
#   apt install osslsigncode
#
# Usage:
#   DROIDDESK_PFX=/path/to/cert.pfx \
#   DROIDDESK_PFX_PASSWORD='cert-password' \
#   release/sign_windows.sh release/work/build-win64/dist/droiddesk.exe \
#       release/work/build-win64/dist/droiddesk-gui.exe \
#       release/output/DroidDesk-Setup-1.0.0.exe
#
# Optional environment variables:
#   DROIDDESK_TS_URL        Timestamp server (default: http://timestamp.digicert.com)
#   DROIDDESK_PUBLISHER_URL Publisher URL embedded in the signature
#
# Without a code-signing certificate Windows SmartScreen shows an
# "Unknown publisher" warning for downloaded executables.
set -e

if ! command -v osslsigncode >/dev/null
then
    echo "ERROR: osslsigncode is not installed (apt install osslsigncode)" >&2
    exit 1
fi

if [[ -z "$DROIDDESK_PFX" || -z "$DROIDDESK_PFX_PASSWORD" ]]
then
    echo "ERROR: set DROIDDESK_PFX and DROIDDESK_PFX_PASSWORD" >&2
    exit 1
fi

if [[ ! -f "$DROIDDESK_PFX" ]]
then
    echo "ERROR: certificate file not found: $DROIDDESK_PFX" >&2
    exit 1
fi

TS_URL="${DROIDDESK_TS_URL:-http://timestamp.digicert.com}"

for file in "$@"
do
    if [[ ! -f "$file" ]]
    then
        echo "ERROR: file not found: $file" >&2
        exit 1
    fi
    echo "Signing: $file"
    args=(
        sign
        -pkcs12 "$DROIDDESK_PFX"
        -pass "$DROIDDESK_PFX_PASSWORD"
        -h sha256
        -n "DroidDesk"
        -ts "$TS_URL"
        -in "$file"
        -out "$file.signed"
    )
    if [[ -n "$DROIDDESK_PUBLISHER_URL" ]]
    then
        args+=(-i "$DROIDDESK_PUBLISHER_URL")
    fi
    osslsigncode "${args[@]}"
    mv -f "$file.signed" "$file"
    if ! osslsigncode verify -in "$file" >/dev/null 2>&1; then
        echo "WARNING: signature added, but verification reported an issue" \
             "(self-signed or untrusted certificate?)" >&2
    fi
    echo "Signed OK: $file"
done
