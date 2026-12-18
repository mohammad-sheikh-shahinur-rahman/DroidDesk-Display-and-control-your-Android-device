#!/bin/bash
set -ex

case "$1" in
    32)
        WINXX=win32
        BUILD_TYPE=cross
        ;;
    64)
        WINXX=win64
        BUILD_TYPE=cross
        ;;
    arm64)
        # Contrary to the Windows x86 builds, which are cross-compiled from
        # Linux, the Windows ARM64 release is built natively on Windows:
        # cross-building from Linux would require a separate LLVM-based
        # toolchain.
        # See <https://github.com/Itamadersomajinc/DroidDesk/pull/6857>
        WINXX=winarm64
        BUILD_TYPE=native
        ;;
    *)
        echo "ERROR: $0 must be called with one argument: 32, 64 or arm64" >&2
        exit 1
        ;;
esac

cd "$(dirname ${BASH_SOURCE[0]})"
. build_common
cd .. # root project dir

WINXX_BUILD_DIR="$WORK_DIR/build-$WINXX"

# Embed the server APK into droiddesk.exe when available (single-file build)
if [[ -n "$DROIDDESK_SERVER_APK" && -f "$DROIDDESK_SERVER_APK" ]]
then
    EMBED_SERVER_ARG="$DROIDDESK_SERVER_APK"
elif [[ -f "server/build/outputs/apk/release/server-release-unsigned.apk" ]]
then
    EMBED_SERVER_ARG="$PWD/server/build/outputs/apk/release/server-release-unsigned.apk"
elif [[ -f "$WORK_DIR/build-server/server/droiddesk-server" ]]
then
    EMBED_SERVER_ARG="$WORK_DIR/build-server/server/droiddesk-server"
else
    EMBED_SERVER_ARG=""
fi

app/deps/adb_windows.sh
app/deps/sdl.sh $WINXX $BUILD_TYPE shared
app/deps/dav1d.sh $WINXX $BUILD_TYPE shared
app/deps/ffmpeg.sh $WINXX $BUILD_TYPE shared
app/deps/libusb.sh $WINXX $BUILD_TYPE shared

DEPS_INSTALL_DIR="$PWD/app/deps/work/install/$WINXX-$BUILD_TYPE-shared"
ADB_INSTALL_DIR="$PWD/app/deps/work/install/adb-windows"

# Never fall back to system libs
unset PKG_CONFIG_PATH
export PKG_CONFIG_LIBDIR="$DEPS_INSTALL_DIR/lib/pkgconfig"

meson_args=(
    -Dc_args="-I$DEPS_INSTALL_DIR/include"
    -Dc_link_args="-L$DEPS_INSTALL_DIR/lib"
    --buildtype=release
    --strip
    -Db_lto=true
    -Dcompile_server=false
    -Dportable=true
)

if [[ -n "$EMBED_SERVER_ARG" ]]
then
    echo "Embedding server: $EMBED_SERVER_ARG"
    meson_args+=(-Dembedded_server="$EMBED_SERVER_ARG")
fi

if [[ "$BUILD_TYPE" == cross ]]
then
    meson_args+=(--cross-file=cross_$WINXX.txt)
fi

rm -rf "$WINXX_BUILD_DIR"
meson setup "$WINXX_BUILD_DIR" "${meson_args[@]}"
ninja -C "$WINXX_BUILD_DIR"

# Build the native Win32 GUI launcher
GUI_BUILD_DIR="$WINXX_BUILD_DIR/gui"
mkdir -p "$GUI_BUILD_DIR"
x86_64-w64-mingw32-windres gui/droiddesk-gui.rc -O coff \
    -o "$GUI_BUILD_DIR/droiddesk-gui.res"
x86_64-w64-mingw32-gcc -O2 -municode -mwindows -DUNICODE -D_UNICODE \
    -o "$GUI_BUILD_DIR/droiddesk-gui.exe" \
    gui/dd_strings.c gui/dd_theme.c gui/dd_qr.c gui/dd_core.c \
    gui/dd_pair.c gui/dd_tools.c gui/dd_panel.c gui/dd_appwin.c gui/dd_main.c \
    "$GUI_BUILD_DIR/droiddesk-gui.res" \
    -lcomctl32 -lcomdlg32 -lshlwapi -lwinhttp -lole32 -lshell32 -luser32 \
    -lgdi32 -ladvapi32 -luxtheme
x86_64-w64-mingw32-strip "$GUI_BUILD_DIR/droiddesk-gui.exe"

# Group intermediate outputs into a 'dist' directory
mkdir -p "$WINXX_BUILD_DIR/dist"
cp "$WINXX_BUILD_DIR"/app/droiddesk.exe "$WINXX_BUILD_DIR/dist/"
cp "$GUI_BUILD_DIR/droiddesk-gui.exe" "$WINXX_BUILD_DIR/dist/"
cp app/data/droiddesk-noconsole.vbs "$WINXX_BUILD_DIR/dist/"
cp app/data/droiddesk.png "$WINXX_BUILD_DIR/dist/"
cp app/data/disconnected.png "$WINXX_BUILD_DIR/dist/"
cp app/data/open_a_terminal_here.bat "$WINXX_BUILD_DIR/dist/"
cp LICENSE "$WINXX_BUILD_DIR/dist/LICENSE.txt"
cp NOTICE "$WINXX_BUILD_DIR/dist/NOTICE.txt"
cp "$DEPS_INSTALL_DIR"/bin/*.dll "$WINXX_BUILD_DIR/dist/"
cp -r "$ADB_INSTALL_DIR"/. "$WINXX_BUILD_DIR/dist/"
