#!/bin/bash
#
# Build the DroidDesk Debian/Ubuntu installer package (.deb).
#
# Usage:
#     VERSION=1.0.0 release/build_linux_installer.sh [x86_64]
#
# The client and server must already be built:
#     release/build_linux.sh x86_64
#     release/build_server.sh
#
set -ex

cd "$(dirname "${BASH_SOURCE[0]}")"
. build_common
cd .. # root project dir

VERSION="${VERSION#v}"

ARCH="${1:-x86_64}"
case "$ARCH" in
    x86_64|amd64)
        DEB_ARCH=amd64
        BUILD_TARGET=linux-x86_64
        ;;
    *)
        echo "ERROR: unsupported Debian architecture: $ARCH (expected x86_64)" >&2
        exit 1
        ;;
esac

if ! command -v dpkg-deb >/dev/null 2>&1
then
    echo "ERROR: dpkg-deb is not installed (apt install dpkg-dev)" >&2
    exit 1
fi

DIST_DIR="${DIST_DIR:-$WORK_DIR/build-$BUILD_TARGET/dist}"
SERVER_FILE="${SERVER_FILE:-$WORK_DIR/build-server/server/droiddesk-server}"
OUT_FILE="${OUT_FILE:-$OUTPUT_DIR/DroidDesk-$VERSION-linux-$DEB_ARCH.deb}"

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

PKG_NAME=droiddesk
STAGE="$WORK_DIR/deb-$PKG_NAME-$VERSION-$DEB_ARCH"
APP_DIR="$STAGE/opt/droiddesk"
DOC_DIR="$STAGE/usr/share/doc/$PKG_NAME"

rm -rf "$STAGE"
mkdir -p \
    "$STAGE/DEBIAN" \
    "$APP_DIR" \
    "$STAGE/usr/bin" \
    "$STAGE/usr/share/applications" \
    "$STAGE/usr/share/icons/hicolor/256x256/apps" \
    "$STAGE/usr/share/man/man1" \
    "$STAGE/usr/share/bash-completion/completions" \
    "$STAGE/usr/share/zsh/site-functions" \
    "$DOC_DIR"

# Keep the portable layout: the client finds adb, its icons and the standalone
# server next to the real executable.
install -m 0755 "$DIST_DIR/droiddesk" "$APP_DIR/droiddesk"
install -m 0755 "$DIST_DIR/adb" "$APP_DIR/adb"
install -m 0755 "$SERVER_FILE" "$APP_DIR/droiddesk-server"
install -m 0644 "$DIST_DIR/droiddesk.png" "$APP_DIR/droiddesk.png"
install -m 0644 "$DIST_DIR/disconnected.png" "$APP_DIR/disconnected.png"

# Expose the CLI through /usr/bin (the symlink is resolved by the client when
# it locates its bundled files).
ln -s /opt/droiddesk/droiddesk "$STAGE/usr/bin/droiddesk"

install -m 0644 app/data/droiddesk.desktop \
    "$STAGE/usr/share/applications/droiddesk.desktop"
install -m 0644 app/data/droiddesk-console.desktop \
    "$STAGE/usr/share/applications/droiddesk-console.desktop"
install -m 0644 app/data/droiddesk.png \
    "$STAGE/usr/share/icons/hicolor/256x256/apps/droiddesk.png"
install -m 0644 app/data/disconnected.png \
    "$STAGE/usr/share/icons/hicolor/256x256/apps/disconnected.png"
install -m 0644 app/data/bash-completion/droiddesk \
    "$STAGE/usr/share/bash-completion/completions/droiddesk"
install -m 0644 app/data/zsh-completion/_droiddesk \
    "$STAGE/usr/share/zsh/site-functions/_droiddesk"
gzip -9 -n -c app/droiddesk.1 > "$STAGE/usr/share/man/man1/droiddesk.1.gz"
chmod 0644 "$STAGE/usr/share/man/man1/droiddesk.1.gz"

install -m 0644 LICENSE "$DOC_DIR/LICENSE"
install -m 0644 NOTICE "$DOC_DIR/NOTICE"
cat > "$DOC_DIR/copyright" <<EOF
Format: https://www.debian.org/doc/packaging-manuals/copyright-format/1.0/
Upstream-Name: DroidDesk
Source: https://github.com/mohammad-sheikh-shahinur-rahman/DroidDesk-Display-and-control-your-Android-device
Files: *
Copyright: 2026 Itamadersomajinc
License: Apache-2.0
 On Debian systems, the full text of the Apache License 2.0 can be found in
 /usr/share/common-licenses/Apache-2.0.
EOF
chmod 0644 "$DOC_DIR/copyright"

INSTALLED_SIZE=$(du -sk "$STAGE" | awk '{print $1}')
cat > "$STAGE/DEBIAN/control" <<EOF
Package: $PKG_NAME
Version: $VERSION
Architecture: $DEB_ARCH
Maintainer: Mohammad Sheikh Shahinur Rahman <shahinalam3546@gmail.com>
Installed-Size: $INSTALLED_SIZE
Depends: libc6 (>= 2.35), libudev1
Section: video
Priority: optional
Homepage: https://github.com/mohammad-sheikh-shahinur-rahman/DroidDesk-Display-and-control-your-Android-device
Description: Display and control your Android device
 DroidDesk mirrors and controls Android devices over USB or Wi-Fi from
 Linux, Windows and macOS. It does not require root access or an app on the
 device. Features include audio forwarding, screen recording, virtual
 displays, camera mirroring, keyboard/mouse/gamepad simulation and OTG mode.
EOF
chmod 0644 "$STAGE/DEBIAN/control"
chmod 0755 "$STAGE/DEBIAN"

mkdir -p "$OUTPUT_DIR"
rm -f "$OUT_FILE"
dpkg-deb --build --root-owner-group "$STAGE" "$OUT_FILE"

echo "Generated '$OUT_FILE'"
dpkg-deb --info "$OUT_FILE"
