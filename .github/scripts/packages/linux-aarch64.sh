# shellcheck shell=bash
# Linux (aarch64) row: the aarch64 AppImage, built by the appimage-aarch64
# release job. Sourced by smoke-package.sh and run on a native arm64 runner.

prepare() {
  sudo apt-get update
  sudo apt-get install -y xvfb xauth libopengl0 libegl1 libxkbcommon0 libxkbcommon-x11-0
  # AppImages need FUSE 2; the package name differs by Ubuntu release.
  sudo apt-get install -y libfuse2t64 || sudo apt-get install -y libfuse2
}

download() {
  gh release download "v$1" -R filesfm/Sync --pattern "files_fm_sync-$1-aarch64.AppImage"
  chmod +x "files_fm_sync-$1-aarch64.AppImage"
}

install_latest() {
  download "$LATEST"
}

install_prelast() {
  download "$PRELAST"
}

update() {
  download "$LATEST"
}

remove() {
  rm -f files_fm_sync-*-aarch64.AppImage
}

# Update keeps the older AppImage next to the new one, so report the highest version present.
installed_version() {
  local file versions=()
  for file in files_fm_sync-*-aarch64.AppImage; do
    [ -e "$file" ] || continue
    file=${file#files_fm_sync-}
    versions+=("${file%-aarch64.AppImage}")
  done
  printf '%s\n' "${versions[@]}" | sort -V | tail -n1
}

is_installed() {
  compgen -G 'files_fm_sync-*-aarch64.AppImage' >/dev/null
}

app_path() {
  echo "$PWD/files_fm_sync-$(installed_version)-aarch64.AppImage"
}

# admin/linux/appimage-launcher forwards any non-empty argv straight to the
# bundled files_fm_synccmd, so invoking the AppImage itself with CLI flags
# is equivalent to invoking the CLI binary directly.
cmd_path() {
  app_path
}
