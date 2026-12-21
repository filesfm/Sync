# shellcheck shell=bash
# Windows (arm64) row: the arm64 .msi installer from the GitHub release,
# driven directly with msiexec. Sourced by smoke-package.sh (runs in Git
# Bash on a native windows-11-arm runner). MSYS2_ARG_CONV_EXCL disables Git
# Bash's path-mangling of single-slash flags like /i and /quiet, which
# msiexec requires verbatim.
export MSYS2_ARG_CONV_EXCL="*"

APP_DISPLAY_NAME_PATTERN="Files.fm Sync*"

prepare() {
  :
}

download() {
  gh release download "v$1" -R filesfm/Sync --pattern "files_fm_sync-$1-arm64.msi" --clobber
}

run_msiexec() {
  local mode=$1 msi=$2 log
  log=$(mktemp)
  if ! msiexec "$mode" "$(cygpath -w "$msi")" /quiet /norestart /l*v "$(cygpath -w "$log")"; then
    cat "$log" >&2
    return 1
  fi
}

install_latest() {
  download "$LATEST"
  run_msiexec /i "files_fm_sync-$LATEST-arm64.msi"
}

install_prelast() {
  download "$PRELAST"
  run_msiexec /i "files_fm_sync-$PRELAST-arm64.msi"
}

update() {
  download "$LATEST"
  run_msiexec /i "files_fm_sync-$LATEST-arm64.msi"
}

remove() {
  local msi
  msi=$(printf '%s\n' files_fm_sync-*-arm64.msi | sort -V | tail -n1)
  run_msiexec /x "$msi"
}

installed_version() {
  powershell.exe -NoProfile -Command "
    (Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\*','HKLM:\SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall\*' -ErrorAction SilentlyContinue |
      Where-Object { \$_.DisplayName -like '$APP_DISPLAY_NAME_PATTERN' } |
      Select-Object -First 1 -ExpandProperty DisplayVersion)
  " 2>/dev/null | tr -d '\r'
}

is_installed() {
  [ -n "$(installed_version)" ]
}

app_path() {
  # shellcheck disable=SC2154 # PROGRAMFILES is set by the Windows runner
  echo "$(cygpath -u "$PROGRAMFILES")/Files.fm Sync 2027/files_fm_sync.exe"
}

# The CLI client is installed next to the GUI one by the same .msi.
cmd_path() {
  # shellcheck disable=SC2154 # PROGRAMFILES is set by the Windows runner
  echo "$(cygpath -u "$PROGRAMFILES")/Files.fm Sync 2027/files_fm_synccmd.exe"
}
