#!/usr/bin/env bash
# Exercises the real in-app auto-updater end to end: install the pre-last release,
# let the running app discover and download the real latest release through its own
# update feed, confirm the GUI's apply action, and verify it lands on $LATEST.
# This is a different choreography from smoke-package.sh's install/update/remove
# cycle (long-running foreground GUI interaction, a local feed server, window
# automation), so it is a separate script rather than another branch of that one.
# Usage: smoke-autoupdate.sh <windows|linux|macos>
# Env from package_versions.py: LATEST, PRELAST, DISCOVERY_ERROR.
# Writes ${RUNNER_TEMP}/status/autoupdate-<key>.json with passing, failing or skipped.
set -euo pipefail

key=$1
here=$(cd "$(dirname "$0")" && pwd)

# The whole test needs one real, stable X server: the app's window, the second
# --showSettings invocation and the AT-SPI automation must all agree on $DISPLAY.
if [ "$key" = linux ] && [ -z "${DISPLAY:-}" ]; then
  exec xvfb-run -a bash "$0" "$@"
fi

status_file=${RUNNER_TEMP:-/tmp}/status/autoupdate-$key.json
mkdir -p "$(dirname "$status_file")"
skipped=false

finish() {
  local code=$?
  if [ "$skipped" = true ]; then
    printf '{"status": "skipped"}\n' > "$status_file"
  elif [ "$code" -eq 0 ]; then
    printf '{"status": "passing"}\n' > "$status_file"
  else
    printf '{"status": "failing"}\n' > "$status_file"
  fi
  exit "$code"
}
trap finish EXIT

fail() {
  echo "::error::autoupdate-$key: $*" >&2
  exit 1
}

step() {
  echo "==> autoupdate-$key: $*"
}

normalize_version() {
  grep -oE '^[0-9]+\.[0-9]+\.[0-9]+' <<<"$1" || true
}

expect_version() {
  local got
  got=$(installed_version)
  if [ "$(normalize_version "$got")" != "$(normalize_version "$1")" ]; then
    fail "expected version $1 installed, found '${got:-none}'"
  fi
}

# After the in-app updater applies, the old filename/package-receipt lookups
# packages/<key>.sh's installed_version() relies on are no longer trustworthy:
# an AppImage self-update replaces the file in place under its old name, and
# Sparkle swaps the macOS bundle without going through pkgutil. --version always
# runs standalone (checked before the single-instance/isRunning() dispatch) and
# prints to stdout on Linux/macOS, so ask the binary itself on those platforms;
# Windows keeps the registry-based installed_version(), which a real msiexec
# install keeps accurate, because --version there pops a blocking QMessageBox.
app_version() {
  case "$key" in
    windows) installed_version ;;
    *) "$app" --version 2>/dev/null | grep -oE '[0-9]+\.[0-9]+\.[0-9]+' | head -n1 ;;
  esac
}

wait_for() {
  local description=$1 timeout=$2 check=$3 waited=0
  step "wait for $description"
  while [ "$waited" -lt "$timeout" ]; do
    if eval "$check"; then
      return 0
    fi
    sleep 2
    waited=$((waited + 2))
  done
  fail "timed out waiting for $description"
}

if [ -n "${DISCOVERY_ERROR:-}" ]; then
  fail "version discovery failed: $DISCOVERY_ERROR"
fi
[ -n "${LATEST:-}" ] || fail "no latest version is published"
if [ -z "${PRELAST:-}" ]; then
  echo "No pre-last version is published for $key; skipping."
  skipped=true
  exit 0
fi

# shellcheck source=/dev/null
source "$here/packages/$key.sh"

workdir=${RUNNER_TEMP:-/tmp}/autoupdate-$key
confdir=$workdir/conf
rm -rf "$workdir"
mkdir -p "$confdir"
cd "$workdir"

step "prepare"
prepare
case "$key" in
  linux) sudo apt-get install -y at-spi2-core python3-pyatspi ;;
esac

step "install pre-last $PRELAST"
install_prelast
expect_version "$PRELAST"

app=$(app_path)
case "$key" in
  windows)
    confdir_native=$(cygpath -w "$confdir")
    export OCC_UPDATE_URL="http://127.0.0.1:8691/feed"
    nohup python3 "$here/update-feed-server.py" windows "$LATEST" 8691 >"$workdir/feed.log" 2>&1 &
    "$app" --confdir "$confdir_native" >"$workdir/app.log" 2>&1 &
    ;;
  linux)
    export OCC_UPDATE_URL="http://127.0.0.1:8691/feed"
    export QT_ACCESSIBILITY=1
    nohup python3 "$here/update-feed-server.py" linux "$LATEST" 8691 >"$workdir/feed.log" 2>&1 &
    "$app" --confdir "$confdir" >"$workdir/app.log" 2>&1 &
    ;;
  macos)
    # No fake feed here: Sparkle verifies the download's EdDSA signature, so only
    # the real production feed can legitimately offer anything it will accept.
    "$app" --confdir "$confdir" >"$workdir/app.log" 2>&1 &
    ;;
esac
app_pid=$!

case "$key" in
  windows | linux)
    wait_for "update download to complete" 90 "grep -rqs 'updateAvailable' '$confdir'"
    step "open Settings and confirm the update"
    "$app" --showSettings >/dev/null 2>&1 &
    disown
    case "$key" in
      windows) powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$(cygpath -w "$here/autoupdate/confirm-windows.ps1")" ;;
      linux) bash "$here/autoupdate/confirm-linux.sh" 60 ;;
    esac
    ;;
  macos)
    # Sparkle's background check interval/jitter isn't externally observable the
    # way OCUpdater's ini key is, so give it a generous fixed head start.
    sleep 60
    step "confirm Sparkle's update prompt"
    bash "$here/autoupdate/confirm-macos.sh" "$(basename "$app")" 120
    ;;
esac

wait_for "the old process to exit" 60 "! kill -0 '$app_pid' 2>/dev/null"
# shellcheck disable=SC2016 # deliberately unexpanded: wait_for evals this check itself
wait_for "the app to relaunch on $LATEST" 120 '[ "$(normalize_version "$(app_version)")" = "$(normalize_version "$LATEST")" ]'

step "remove"
if [ "$key" = windows ]; then
  # remove() uninstalls by the newest files_fm_sync-*.msi in cwd; only $PRELAST's
  # is there so far (the in-app updater downloaded $LATEST's elsewhere), so fetch
  # it too before removing, same as smoke-package.sh's update() step does.
  download "$LATEST"
fi
remove

step "all checks passed"
