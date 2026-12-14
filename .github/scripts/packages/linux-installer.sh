# shellcheck shell=bash

PKGID="com.files.fm.sync"
TARGETDIR="/opt/files_fm_sync"

prepare() {
  sudo apt-get update
  sudo apt-get install -y xvfb xauth libopengl0 libegl1 libxkbcommon0 libxkbcommon-x11-0
}

download() {
  gh release download "v$1" -R filesfm/Sync --pattern "files_fm_sync-$1-x86_64.run" --clobber
  chmod +x "files_fm_sync-$1-x86_64.run"
}

install_latest() {
  download "$LATEST"
  sudo "./files_fm_sync-$LATEST-x86_64.run" --al --am -c in "$PKGID"
  echo "$LATEST" | sudo tee "$TARGETDIR.version" >/dev/null
}

install_prelast() {
  download "$PRELAST"
  sudo "./files_fm_sync-$PRELAST-x86_64.run" --al --am -c in "$PKGID"
  echo "$PRELAST" | sudo tee "$TARGETDIR.version" >/dev/null
}

update() {
  download "$LATEST"
  sudo "$TARGETDIR/maintenancetool" --al --am -c purge
  sudo "./files_fm_sync-$LATEST-x86_64.run" --al --am -c in "$PKGID"
  echo "$LATEST" | sudo tee "$TARGETDIR.version" >/dev/null
}

remove() {
  sudo "$TARGETDIR/maintenancetool" --al --am -c purge
  sudo rm -f "$TARGETDIR.version"
}

installed_version() {
  cat "$TARGETDIR.version" 2>/dev/null
}

is_installed() {
  [ -x "$TARGETDIR/maintenancetool" ]
}

app_path() {
  echo "$TARGETDIR/bin/files_fm_sync"
}
