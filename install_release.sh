#!/usr/bin/env bash
set -e

BUILDDIR=build-auto
PREBUILT_SERVER_URL=https://github.com/mohammad-sheikh-shahinur-rahman/DroidDesk-Display-and-control-your-Android-device/releases/download/v1.0.0/droiddesk-server-v1.0.0
PREBUILT_SERVER_SHA256=63e812e87867c15ca3b825bad23654e4976ee87f3f86b3a473f4f4d8c2fb6b35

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
