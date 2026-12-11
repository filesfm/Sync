#!/usr/bin/env bash
# Finds and clicks Sparkle's own "Install Update" button (its standard, unchanged
# button label across Sparkle-based apps) via System Events UI scripting.
# Usage: confirm-macos.sh <app-process-name> [timeout-seconds]
set -euo pipefail

process_name=$1
timeout=${2:-120}
deadline=$((SECONDS + timeout))

while [ "$SECONDS" -lt "$deadline" ]; do
  clicked=$(osascript <<OSA
tell application "System Events"
  if not (exists process "$process_name") then return "false"
  tell process "$process_name"
    repeat with w in windows
      if exists (button "Install Update" of w) then
        click (button "Install Update" of w)
        return "true"
      end if
    end repeat
  end tell
  return "false"
end tell
OSA
)
  if [ "$clicked" = "true" ]; then
    exit 0
  fi
  sleep 2
done

echo "::error::Sparkle 'Install Update' button not found within ${timeout}s" >&2
exit 1
