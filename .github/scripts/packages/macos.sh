# shellcheck shell=bash
# macOS row of the README tables: the signed .pkg installer from the GitHub release.
# Sourced by smoke-package.sh.

PKG_RECEIPT_ID="com.files.fm.sync"
APP_PATH="/Applications/Files.fm Sync 2027.app"

prepare() {
  :
}

download() {
  gh release download "v$1" -R filesfm/Sync --pattern "files_fm_sync-$1.pkg" --clobber
}

install_latest() {
  download "$LATEST"
  sudo installer -pkg "files_fm_sync-$LATEST.pkg" -target /
}

install_prelast() {
  download "$PRELAST"
  sudo installer -pkg "files_fm_sync-$PRELAST.pkg" -target /
}

update() {
  download "$LATEST"
  sudo installer -pkg "files_fm_sync-$LATEST.pkg" -target /
}

remove() {
  sudo rm -rf "$APP_PATH"
  sudo pkgutil --forget "$PKG_RECEIPT_ID" >/dev/null 2>&1 || true
}

installed_version() {
  pkgutil --pkg-info "$PKG_RECEIPT_ID" 2>/dev/null | awk '/^version:/{print $2}'
}

is_installed() {
  pkgutil --pkg-info "$PKG_RECEIPT_ID" >/dev/null 2>&1
}

app_path() {
  local exe
  exe=$(/usr/libexec/PlistBuddy -c 'Print :CFBundleExecutable' "$APP_PATH/Contents/Info.plist")
  echo "$APP_PATH/Contents/MacOS/$exe"
}

# The CLI client is installed next to the GUI one inside the same bundle.
cmd_path() {
  echo "$APP_PATH/Contents/MacOS/files_fm_synccmd"
}
