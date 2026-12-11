#!/usr/bin/env bash
# Finds and clicks the Settings dialog's "Restart & Update" button, opened via the
# app's --showSettings flag, through the AT-SPI accessibility tree (Qt's accessible
# name for a QPushButton is its visible text, not its objectName).
# Usage: confirm-linux.sh [timeout-seconds]
set -euo pipefail

timeout=${1:-60}

QT_ACCESSIBILITY=1 python3 - "$timeout" <<'PY'
import sys
import time

import pyatspi

timeout = int(sys.argv[1])
target = "Restart & Update"


def find_button(obj, depth=0):
    if depth > 40:
        return None
    try:
        if obj.getRoleName() == "push button" and obj.name == target:
            return obj
        for i in range(obj.childCount):
            found = find_button(obj.getChildAtIndex(i), depth + 1)
            if found is not None:
                return found
    except Exception:
        pass
    return None


desktop = pyatspi.Registry.getDesktop(0)
deadline = time.time() + timeout
button = None
while time.time() < deadline and button is None:
    for i in range(desktop.childCount):
        button = find_button(desktop.getChildAtIndex(i))
        if button is not None:
            break
    if button is None:
        time.sleep(1)

if button is None:
    sys.exit(f"'{target}' button not found within {timeout}s")

button.queryAction().doAction(0)
PY
