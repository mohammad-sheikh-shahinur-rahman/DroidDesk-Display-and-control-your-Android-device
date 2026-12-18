#!/usr/bin/env bash
set -e

BUILDDIR=build-auto
PREBUILT_SERVER_URL=https://github.com/Itamadersomajinc/DroidDesk/releases/download/v1.0.0/droiddesk-server-v1.0.0
PREBUILT_SERVER_SHA256=7adb82c9634e015df3b34d7eef44a2a0fde4cd2a5d302a886e438e47f15c1739

echo "[droiddesk] Downloading prebuilt server..."
wget "$PREBUILT_SERVER_URL" -O droiddesk-server
echo "[droiddesk] Verifying prebuilt server..."
echo "$PREBUILT_SERVER_SHA256  droiddesk-server" | sha256sum --check

echo "[droiddesk] Building client..."
rm -rf "$BUILDDIR"
meson setup "$BUILDDIR" --buildtype=release --strip -Db_lto=true \
    -Dprebuilt_server=droiddesk-server
cd "$BUILDDIR"
ninja

echo "[droiddesk] Installing (sudo)..."
sudo ninja install
