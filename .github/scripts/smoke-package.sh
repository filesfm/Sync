#!/usr/bin/env bash
# Runs the README install lifecycle for one package row:
#   install latest -> run 20 s -> CLI smoke test -> remove -> install pre-last
#   -> run 20 s -> CLI smoke test -> update -> run 20 s -> CLI smoke test
#   -> remove.
# The CLI smoke test is skipped for a package whose packages/<key>.sh does
# not define cmd_path.
# Usage: smoke-package.sh <key>
# Env from package_versions.py: LATEST, PRELAST, DISCOVERY_ERROR.
# Writes ${RUNNER_TEMP}/status/<key>.json with passing, failing or skipped.
set -euo pipefail

key=$1
here=$(cd "$(dirname "$0")" && pwd)
status_file=${RUNNER_TEMP:-/tmp}/status/$key.json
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
  echo "::error::$key: $*" >&2
  exit 1
}

step() {
  echo "==> $key: $*"
}

normalize_version() {
  # The leading x.y.z numeric part: trims noise like a Windows installer's
  # extra 4th build field (e.g. "3.16.48.142").
  grep -oE '^[0-9]+\.[0-9]+\.[0-9]+' <<<"$1" || true
}

expect_version() {
  local got
  got=$(installed_version)
  if [ "$(normalize_version "$got")" != "$(normalize_version "$1")" ]; then
    fail "expected version $1 installed, found '${got:-none}'"
  fi
}

expect_removed() {
  if is_installed; then
    fail "package still installed after removal"
  fi
}

run_app() {
  step "run for 20 seconds"
  bash "$here/run-for-20s.sh" "$(app_path)"
}

run_cmd() {
  if ! declare -f cmd_path >/dev/null; then
    return
  fi
  step "CLI client smoke test"
  bash "$here/smoke-cmd.sh" "$(cmd_path)"
}

if [ -n "${DISCOVERY_ERROR:-}" ]; then
  fail "version discovery failed: $DISCOVERY_ERROR"
fi

# shellcheck source=/dev/null
source "$here/packages/$key.sh"

workdir=${RUNNER_TEMP:-/tmp}/smoke-$key
mkdir -p "$workdir"
cd "$workdir"

step "prepare"
prepare

[ -n "${LATEST:-}" ] || fail "no latest version is published"

step "install latest $LATEST"
install_latest
expect_version "$LATEST"
run_app
run_cmd

# Packages whose channel exposes version history (install_prelast is defined)
# also get the pre-last-install -> update cycle. A channel with no history API
# would only get the install/remove check above and skip straight to the
# final removal below; all current channels define install_prelast.
if declare -f install_prelast >/dev/null; then
  step "remove"
  remove
  expect_removed

  # Packages with no pre-last version yet are skipped for now, as a whole.
  if [ -z "${PRELAST:-}" ]; then
    echo "No pre-last version is published for $key; skipping the rest."
    skipped=true
    exit 0
  fi

  step "install pre-last $PRELAST"
  install_prelast
  expect_version "$PRELAST"
  run_app
  run_cmd

  step "update to $LATEST"
  update
  expect_version "$LATEST"
  run_app
  run_cmd
fi

step "remove"
remove
expect_removed

step "all checks passed"
