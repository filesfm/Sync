#!/usr/bin/env python3
"""Find the latest and pre-last (second-newest) published Files.fm Sync version per package.

All four packages (macOS .pkg, Windows .msi, Linux AppImage, FreeBSD tarball) are plain
GitHub Release assets, so each is just "the newest release that ships this asset name" with
no external package-manager API involved. "latest" is the newest version; "prelast" is the
second-newest. A channel that cannot be queried gets an "error" field instead of aborting, so
the other channels still publish.
"""

import json
import re
import subprocess
import sys

REPO = "filesfm/Sync"

ASSET_NAME = {
    "macos": "files_fm_sync-{version}.pkg",
    "windows": "files_fm_sync-{version}.msi",
    "windows-arm64": "files_fm_sync-{version}-arm64.msi",
    "linux": "files_fm_sync-{version}.AppImage",
    "linux-aarch64": "files_fm_sync-{version}-aarch64.AppImage",
    "linux-installer": "files_fm_sync-{version}-x86_64.run",
    "freebsd": "files_fm_sync-{version}-freebsd15-amd64.tar.xz",
}


def gh(*args):
    return subprocess.run(["gh", *args], check=True, capture_output=True, text=True).stdout


def sort_key(version):
    # "v0.5.22" and "0.5.22" both compare by their numeric part.
    return tuple(int(part) for part in re.search(r"\d+(?:\.\d+)*", version).group(0).split("."))


def channel(key):
    asset_name = ASSET_NAME[key]
    releases = json.loads(
        gh("release", "list", "-R", REPO, "--exclude-drafts", "--exclude-pre-releases",
           "--limit", "30", "--json", "tagName")
    )
    tags = sorted((r["tagName"] for r in releases), key=sort_key, reverse=True)
    versions = []
    for tag in tags:
        version = tag.removeprefix("v")
        assets = gh("release", "view", tag, "-R", REPO, "--json", "assets",
                    "--jq", ".assets[].name").split()
        if asset_name.format(version=version) in assets:
            versions.append(version)
            if len(versions) == 2:
                break
    return {
        "latest": versions[0] if versions else "",
        "prelast": versions[1] if len(versions) > 1 else "",
    }


def main():
    versions = {}
    for key in ASSET_NAME:
        try:
            versions[key] = channel(key)
        except Exception as error:  # noqa: BLE001 - report per channel, keep going
            versions[key] = {"latest": "", "prelast": "", "error": str(error)}
    json.dump(versions, sys.stdout, indent=2)
    print()


if __name__ == "__main__":
    main()
