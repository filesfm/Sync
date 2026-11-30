#!/usr/bin/env python3
import re
import subprocess
import sys

SECTION_ORDER = [
    "feat", "fix", "perf", "refactor", "docs",
    "build", "ci", "test", "style", "chore", "revert", "other",
]

HEADINGS = {
    "feat": "Features",
    "fix": "Fixes",
    "perf": "Performance",
    "refactor": "Refactoring",
    "docs": "Documentation",
    "build": "Build",
    "ci": "CI",
    "test": "Tests",
    "style": "Style",
    "chore": "Chores",
    "revert": "Reverts",
    "other": "Other",
}

COMMIT_RE = re.compile(r"^(?P<type>\w+)(?:\((?P<scope>[^)]+)\))?!?:\s*(?P<desc>.+)$")
VERSION_BUMP_RE = re.compile(r"^chore:\s*bump version to\s")


def run_git(*args):
    return subprocess.run(
        ["git", *args], capture_output=True, text=True, check=True
    ).stdout.strip()


def previous_tag(ref):
    try:
        return run_git("describe", "--tags", "--abbrev=0", f"{ref}^")
    except subprocess.CalledProcessError:
        return None


def main():
    ref = sys.argv[1]
    prev = previous_tag(ref)
    commit_range = f"{prev}..{ref}" if prev else ref
    log = run_git("log", "--no-merges", "--pretty=format:%s", commit_range)

    sections = {key: [] for key in SECTION_ORDER}
    for subject in log.splitlines():
        subject = subject.strip()
        if not subject or VERSION_BUMP_RE.match(subject):
            continue

        match = COMMIT_RE.match(subject)
        commit_type = match.group("type") if match else None
        if match and commit_type in HEADINGS:
            scope = match.group("scope")
            desc = match.group("desc")
            line = f"**{scope}:** {desc}" if scope else desc
            sections[commit_type].append(line)
        else:
            sections["other"].append(subject)

    lines = ["## What's New", ""]
    for key in SECTION_ORDER:
        items = sections[key]
        if not items:
            continue
        lines.append(f"### {HEADINGS[key]}")
        lines.extend(f"- {item}" for item in items)
        lines.append("")

    print("\n".join(lines).rstrip() + "\n")


if __name__ == "__main__":
    main()
