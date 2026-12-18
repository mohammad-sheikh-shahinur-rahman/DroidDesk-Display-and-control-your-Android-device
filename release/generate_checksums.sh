#!/bin/bash
set -ex
cd "$(dirname ${BASH_SOURCE[0]})"
. build_common

cd "$OUTPUT_DIR"
sha256sum "droiddesk-server-$VERSION" \
    "droiddesk-linux-x86_64-$VERSION.tar.gz" \
    "droiddesk-win32-$VERSION.zip" \
    "droiddesk-win64-$VERSION.zip" \
    "droiddesk-winarm64-$VERSION.zip" \
    "droiddesk-macos-aarch64-$VERSION.tar.gz" \
    "droiddesk-macos-x86_64-$VERSION.tar.gz" \
        | tee SHA256SUMS.txt
echo "Release checksums generated in $PWD/SHA256SUMS.txt"
