#!/usr/bin/env bash
# Invokes the CLI sync client (nextcloudcmd, built as files_fm_synccmd) to
# catch a broken build or package: the help text must exit 0, and a bad
# source dir must fail cleanly rather than crash. The path given may be the
# raw binary, or (on Linux) the GUI AppImage, which forwards any non-empty
# argv straight to the bundled files_fm_synccmd -- so every check below
# passes at least one argument, never a truly empty argv.
# Usage: smoke-cmd.sh <path-to-cmd-binary-or-appimage>
set -euo pipefail

bin=$1

fail() {
  echo "::error::$bin: $*" >&2
  exit 1
}

step() {
  echo "==> $(basename "$bin"): $*"
}

[ -x "$bin" ] || fail "binary not found or not executable"

step "--help"
out=$("$bin" --help 2>&1) || fail "--help exited non-zero"
grep -qi "usage" <<<"$out" || fail "--help output did not mention usage"

step "nonexistent source dir"
if out=$("$bin" /nonexistent-smoke-test-dir https://example.invalid 2>&1); then
  fail "invalid source dir did not make it exit non-zero"
fi
grep -qi "does not exist" <<<"$out" || fail "did not report the missing source dir"

step "all checks passed"
