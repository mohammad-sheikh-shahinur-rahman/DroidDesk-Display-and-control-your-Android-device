#!/bin/bash
#
# Build the DroidDesk macOS installer (.pkg) and disk image (.dmg).
#
# Usage:
#     VERSION=1.0.0 release/package_macos_installer.sh <aarch64|x86_64>
#
# The client and server must already be built:
#     release/build_macos.sh aarch64
#     release/build_server.sh
#
# The package installs to /usr/local:
#   /usr/local/bin/droiddesk                  -> symlink
#   /usr/local/lib/droiddesk/                 -> client, server, adb, icons
#   /usr/local/share/man/man1/droiddesk.1
#   /usr/local/share/{bash-completion,zsh}/...
#
set -ex

cd "$(dirname "${BASH_SOURCE[0]}")"
. build_common
cd .. # root project dir

VERSION="${VERSION#v}"

if [[ $# != 1 ]]
then
    echo "Syntax: $0 <aarch64|x86_64>" >&2
    exit 1
fi

ARCH="$1"
case "$ARCH" in
    aarch64|arm64)
        BUILD_TARGET=macos-aarch64
        LABEL=arm64
        ;;
    x86_64)
        BUILD_TARGET=macos-x86_64
        LABEL=x86_64
        ;;
    *)
        echo "ERROR: unsupported macOS architecture: $ARCH" >&2
        exit 1
        ;;
esac

if ! command -v pkgbuild >/dev/null 2>&1 || ! command -v hdiutil >/dev/null 2>&1
then
    echo "ERROR: pkgbuild and hdiutil are required (macOS only)" >&2
    exit 1
fi

DIST_DIR="${DIST_DIR:-$WORK_DIR/build-$BUILD_TARGET/dist}"
SERVER_FILE="${SERVER_FILE:-$WORK_DIR/build-server/server/droiddesk-server}"
PKG_FILE="${PKG_FILE:-$OUTPUT_DIR/DroidDesk-$VERSION-macos-$LABEL.pkg}"
DMG_FILE="${DMG_FILE:-$OUTPUT_DIR/DroidDesk-$VERSION-macos-$LABEL.dmg}"

if [[ ! -x "$DIST_DIR/droiddesk" ]]
then
    echo "ERROR: client binary not found: $DIST_DIR/droiddesk" >&2
    exit 1
fi
if [[ ! -f "$SERVER_FILE" ]]
then
    echo "ERROR: server package not found: $SERVER_FILE" >&2
    exit 1
fi

PKG_ID=com.droiddesk.client
ROOT="$WORK_DIR/pkg-macos-$LABEL/root"
APP_DIR="$ROOT/usr/local/lib/droiddesk"
DMG_STAGE="$WORK_DIR/dmg-macos-$LABEL"

rm -rf "$ROOT" "$DMG_STAGE"
mkdir -p \
    "$APP_DIR" \
    "$ROOT/usr/local/bin" \
    "$ROOT/usr/local/share/man/man1" \
    "$ROOT/usr/local/share/bash-completion/completions" \
    "$ROOT/usr/local/share/zsh/site-functions" \
    "$DMG_STAGE"

# Keep the portable layout so the client finds adb, icons and the standalone
# server next to the real executable.
install -m 0755 "$DIST_DIR/droiddesk" "$APP_DIR/droiddesk"
install -m 0755 "$DIST_DIR/adb" "$APP_DIR/adb"
install -m 0755 "$SERVER_FILE" "$APP_DIR/droiddesk-server"
install -m 0644 "$DIST_DIR/droiddesk.png" "$APP_DIR/droiddesk.png"
install -m 0644 "$DIST_DIR/disconnected.png" "$APP_DIR/disconnected.png"
install -m 0644 LICENSE "$APP_DIR/LICENSE"
install -m 0644 NOTICE "$APP_DIR/NOTICE"

ln -s ../lib/droiddesk/droiddesk "$ROOT/usr/local/bin/droiddesk"
install -m 0644 app/droiddesk.1 "$ROOT/usr/local/share/man/man1/droiddesk.1"
install -m 0644 app/data/bash-completion/droiddesk \
    "$ROOT/usr/local/share/bash-completion/completions/droiddesk"
install -m 0644 app/data/zsh-completion/_droiddesk \
    "$ROOT/usr/local/share/zsh/site-functions/_droiddesk"

mkdir -p "$OUTPUT_DIR"
rm -f "$PKG_FILE" "$DMG_FILE"

pkgbuild \
    --root "$ROOT" \
    --identifier "$PKG_ID" \
    --version "$VERSION" \
    --install-location "/" \
    --ownership recommended \
    "$PKG_FILE"

cp "$PKG_FILE" "$DMG_STAGE/"
cat > "$DMG_STAGE/Install DroidDesk.txt" <<EOF
DroidDesk $VERSION for macOS ($LABEL)
=====================================

1. Double-click DroidDesk-$VERSION-macos-$LABEL.pkg.
2. Follow the Installer. DroidDesk is installed in /usr/local.
3. Open Terminal and run:

       droiddesk

The client includes adb, the Android server and all required files, so no
separate dependencies are needed. Enable USB debugging on your Android device
(Android 5.0 / API 21 or newer). Audio forwarding requires Android 11+.

The installer is not code-signed. If macOS blocks it, open
System Settings > Privacy & Security and choose "Open Anyway" for the package,
then run the Installer again.

Project:
https://github.com/mohammad-sheikh-shahinur-rahman/DroidDesk-Display-and-control-your-Android-device
EOF

hdiutil create \
    -volname "DroidDesk $VERSION" \
    -srcfolder "$DMG_STAGE" \
    -ov \
    -format UDZO \
    "$DMG_FILE"

echo "Generated '$PKG_FILE'"
echo "Generated '$DMG_FILE'"
