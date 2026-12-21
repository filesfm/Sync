# shellcheck shell=bash
# FreeBSD row of the README tables: the self-contained .tar.xz bundle from the
# GitHub release, built by admin/freebsd/make-bundle.sh. The FreeBSD VM guest
# has neither a package manager serving this app nor the `gh` CLI, so assets
# are fetched by their predictable GitHub release download URL instead.
# Sourced by smoke-package.sh. Runs with no display: the Qt "offscreen"
# platform plugin stands in for a real X/Wayland session.
export QT_QPA_PLATFORM=offscreen

BASE_URL="https://github.com/filesfm/Sync/releases/download"
INSTALL_DIR="$PWD/install"

bundle_name() {
  echo "files_fm_sync-$1-freebsd15-amd64"
}

prepare() {
  :
}

download() {
  curl -fL -o "$(bundle_name "$1").tar.xz" "$BASE_URL/v$1/$(bundle_name "$1").tar.xz"
}

extract() {
  rm -rf "$INSTALL_DIR"
  mkdir -p "$INSTALL_DIR"
  tar xJf "$(bundle_name "$1").tar.xz" -C "$INSTALL_DIR"
  echo "$1" > "$INSTALL_DIR/.smoke-version"
}

install_latest() {
  download "$LATEST"
  extract "$LATEST"
}

install_prelast() {
  download "$PRELAST"
  extract "$PRELAST"
}

update() {
  download "$LATEST"
  extract "$LATEST"
}

remove() {
  rm -rf "$INSTALL_DIR"
  rm -f ./*-freebsd15-amd64.tar.xz
}

installed_version() {
  cat "$INSTALL_DIR/.smoke-version" 2>/dev/null || true
}

is_installed() {
  [ -f "$INSTALL_DIR/.smoke-version" ]
}

app_path() {
  echo "$INSTALL_DIR/$(bundle_name "$(installed_version)")/files_fm_sync"
}

# admin/freebsd/make-bundle.sh ships the CLI client next to the GUI one.
cmd_path() {
  echo "$INSTALL_DIR/$(bundle_name "$(installed_version)")/files_fm_synccmd"
}
