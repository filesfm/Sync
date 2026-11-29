#!/bin/sh
# Build a self-contained Files.fm Sync tarball on FreeBSD.
# Usage: make-bundle.sh <stage-dir (DESTDIR of cmake --install)> <out-dir> [archive-name]
set -eu

STAGE=$1/usr/local
OUT=$2
QT=/usr/local/lib/qt6
VER=$(basename "$(ls "$STAGE"/lib/libfiles_fm_syncsync.so.*.*.*)" | sed 's/.*\.so\.//')
ABI=$(uname -r | cut -d. -f1)
NAME=${3:-files-fm-sync-$VER-freebsd$ABI-$(uname -m)}
B=$OUT/$NAME

rm -rf "$B"
mkdir -p "$B/bin" "$B/lib" "$B/plugins" "$B/qml" "$B/libexec" "$B/translations" "$B/share"

# --- 1. The application itself -------------------------------------------
cp -p "$STAGE/bin/files_fm_sync" "$STAGE/bin/files_fm_synccmd" "$B/bin/"
cp -a "$STAGE"/lib/libfiles_fm_sync* "$STAGE"/lib/files_fm_sync*.so "$B/lib/"
# Read from next to the binary when /usr/local/etc/<app>/ has none.
cp "$STAGE"/etc/*/sync-exclude.lst "$B/bin/"
cp -R "$STAGE/share/applications" "$STAGE/share/icons" "$STAGE/share/mime" "$B/share/"

# --- 2. Qt plugins, QML modules, WebEngine ---------------------------------
for d in platforms platformthemes platforminputcontexts imageformats iconengines \
         tls sqldrivers networkinformation multimedia xcbglintegrations \
         wayland-shell-integration wayland-graphics-integration-client \
         wayland-decoration-client; do
    [ -d "$QT/plugins/$d" ] && cp -R "$QT/plugins/$d" "$B/plugins/"
done
# The GTK3 theme would drag in all of GTK; the portal theme is enough.
rm -f "$B/plugins/platformthemes/libqgtk3.so"
# Database drivers other than SQLite need client libraries we don't ship.
find "$B/plugins/sqldrivers" -type f ! -name 'libqsqlite.so' -delete

# Modules found by: qmlimportscanner -rootPath src/gui -importPath $QT/qml
for m in QML QtQml QtQuick Qt5Compat QtMultimedia Qt/labs/folderlistmodel Qt/labs/platform; do
    mkdir -p "$B/qml/$(dirname "$m")"
    cp -R "$QT/qml/$m" "$B/qml/$m"
done

cp /usr/local/libexec/qt6/QtWebEngineProcess "$B/libexec/"
cp -R /usr/local/share/qt6/resources "$B/resources"
cp -R /usr/local/share/qt6/translations/qtwebengine_locales "$B/translations/"

# Qt reads qt.conf from the executable's directory; both the app and the
# WebEngine helper process need one so every path resolves inside the bundle.
for d in bin libexec; do
    cat > "$B/$d/qt.conf" <<'EOF'
[Paths]
Prefix=..
Libraries=lib
Plugins=plugins
QmlImports=qml
LibraryExecutables=libexec
Data=.
Translations=translations
EOF
done

# --- 3. Shared libraries ---------------------------------------------------
# Leave out what must match the user's graphics stack and X/Wayland server
# (same idea as AppImage's excludelist); base-system libs (/lib, /usr/lib) are
# never copied.
XCB_UTIL='^libxcb-(cursor|icccm|image|keysyms|render-util|util|ewmh)\.'
EXCLUDE='^(libGL|libEGL|libGLX|libGLdispatch|libOpenGL|libglapi|libgbm|libdrm|libvulkan|libX|libxcb|libxshmfence|libwayland-|libfontconfig|libfreetype)'

ELFS=$(find "$B/bin" "$B/lib" "$B/libexec" "$B/plugins" "$B/qml" -type f \( -name '*.so*' -o -perm -u+x \) \
       -exec sh -c 'file -b "$1" | grep -q ^ELF && echo "$1"' _ {} \;)

LD_LIBRARY_PATH=$B/lib ldd -f '%p\n' $ELFS 2>/dev/null | sort -u | while read -r lib; do
    case $lib in
        /lib/*|/usr/lib/*|"$B"/*) continue ;;
        /*) ;;
        *) continue ;;   # [vdso] and other non-file entries
    esac
    base=$(basename "$lib")
    # xcb-util helpers are separate packages, not part of every X install: ship them.
    if ! echo "$base" | grep -Eq "$XCB_UTIL"; then
        echo "$base" | grep -Eq "$EXCLUDE" && continue
    fi
    [ -e "$B/lib/$base" ] || cp -L "$lib" "$B/lib/$base"
done

# Anything still unresolved with only the bundle on the path is a packaging bug.
LD_LIBRARY_PATH=$B/lib ldd $ELFS 2>/dev/null | grep 'not found' | sort -u | sed 's/^/WARNING: /' >&2 || true

# --- 4. Launchers ------------------------------------------------------------
# A compiled launcher, not a shell script: Nautilus opens a terminal for
# executable scripts. It runs bin/<its own name>, so one build serves both.
cc -O2 -Wall -o "$B/files_fm_sync" "$(dirname "$0")/launcher.c"
strip "$B/files_fm_sync"
cp -p "$B/files_fm_sync" "$B/files_fm_synccmd"

# --- 5. Archive -------------------------------------------------------------
tar -C "$OUT" -cJf "$OUT/$NAME.tar.xz" "$NAME"
echo "$OUT/$NAME.tar.xz"
