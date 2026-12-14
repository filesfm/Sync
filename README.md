# Files.fm Sync

Files.fm Sync is a desktop client that keeps local folders continuously synchronized with your [Files.fm](https://files.fm) account.

## SonarQube

[![Quality gate status](https://sonarcloud.io/api/project_badges/measure?project=filesfm_Sync&metric=alert_status)](https://sonarcloud.io/summary/new_code?id=filesfm_Sync)
[![Coverage](https://sonarcloud.io/api/project_badges/measure?project=filesfm_Sync&metric=coverage)](https://sonarcloud.io/summary/new_code?id=filesfm_Sync)
[![Security Rating](https://sonarcloud.io/api/project_badges/measure?project=filesfm_Sync&metric=security_rating)](https://sonarcloud.io/summary/new_code?id=filesfm_Sync)

## Package status

| Package         | Latest version                                                                                                                                                     | Test status                                                                                                                                                                                                                       |
| ---------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| macOS (.pkg)    | ![macOS version](https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2Ffilesfm%2FSync%2Fpackage-status%2Fbadges%2Fmacos-version.json)     | [![macOS test](https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2Ffilesfm%2FSync%2Fpackage-status%2Fbadges%2Fmacos-status.json)](https://github.com/filesfm/Sync/actions/workflows/package-smoke.yml)     |
| Windows (.msi)  | ![Windows version](https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2Ffilesfm%2FSync%2Fpackage-status%2Fbadges%2Fwindows-version.json) | [![Windows test](https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2Ffilesfm%2FSync%2Fpackage-status%2Fbadges%2Fwindows-status.json)](https://github.com/filesfm/Sync/actions/workflows/package-smoke.yml) |
| Windows (.msi, arm64) | ![Windows arm64 version](https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2Ffilesfm%2FSync%2Fpackage-status%2Fbadges%2Fwindows-arm64-version.json) | [![Windows arm64 test](https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2Ffilesfm%2FSync%2Fpackage-status%2Fbadges%2Fwindows-arm64-status.json)](https://github.com/filesfm/Sync/actions/workflows/package-smoke.yml) |
| Linux (AppImage) | ![Linux version](https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2Ffilesfm%2FSync%2Fpackage-status%2Fbadges%2Flinux-version.json)     | [![Linux test](https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2Ffilesfm%2FSync%2Fpackage-status%2Fbadges%2Flinux-status.json)](https://github.com/filesfm/Sync/actions/workflows/package-smoke.yml)     |
| Linux (AppImage, aarch64) | ![Linux aarch64 version](https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2Ffilesfm%2FSync%2Fpackage-status%2Fbadges%2Flinux-aarch64-version.json) | [![Linux aarch64 test](https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2Ffilesfm%2FSync%2Fpackage-status%2Fbadges%2Flinux-aarch64-status.json)](https://github.com/filesfm/Sync/actions/workflows/package-smoke.yml) |
| Linux (.run installer) | ![Linux installer version](https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2Ffilesfm%2FSync%2Fpackage-status%2Fbadges%2Flinux-installer-version.json) | [![Linux installer test](https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2Ffilesfm%2FSync%2Fpackage-status%2Fbadges%2Flinux-installer-status.json)](https://github.com/filesfm/Sync/actions/workflows/package-smoke.yml) |
| FreeBSD (.tar.xz) | ![FreeBSD version](https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2Ffilesfm%2FSync%2Fpackage-status%2Fbadges%2Ffreebsd-version.json) | [![FreeBSD test](https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2Ffilesfm%2FSync%2Fpackage-status%2Fbadges%2Ffreebsd-status.json)](https://github.com/filesfm/Sync/actions/workflows/package-smoke.yml) |

## Contents

- [Supported Operating Systems](#supported-operating-systems)
- [Installing](#installing)
- [Removing](#removing)

---

## Supported operating systems

- macOS
- Windows
- Linux
- FreeBSD

---

## Installing

| Operating system  | Instructions                                                                                   |
| ------------------ | ---------------------------------------------------------------------------------------------------------------------------------------------- |
| macOS (.pkg)      | Download from the latest release, e.g. `files_fm_sync-3.16.48.pkg`, and open it.                   |
| Windows (.msi)    | Download from the latest release, e.g. `files_fm_sync-3.16.48.msi`, and run it.                    |
| Linux (AppImage)  | Download from the latest release, e.g. `files_fm_sync-3.16.48.AppImage`, then `chmod +x` and run it. |
| Linux (.run installer) | Download from the latest release, e.g. `files_fm_sync-3.16.48-x86_64.run`, `chmod +x` it and run it. Installs to `/opt/files_fm_sync`. |
| FreeBSD (.tar.xz) | Download from the latest release, e.g. `files_fm_sync-3.16.48-freebsd15-amd64.tar.xz`, and extract it. |

---

## Removing

| Operating system  | Instructions                                                                       |
| ------------------ | -------------------------------------------------------------------------------------------------- |
| macOS (.pkg)      | Delete `/Applications/Files.fm Sync 2027.app`.                                                      |
| Windows (.msi)    | Uninstall "Files.fm Sync 2027" from "Apps & features", or run the `.msi` again and choose Remove.    |
| Linux (AppImage)  | Delete the `.AppImage` file.                                                                         |
| Linux (.run installer) | Run the "Repair or Remove Files.fm Sync 2027" menu entry and choose Remove, or run `/opt/files_fm_sync/maintenancetool --al --am -c purge`. |
| FreeBSD (.tar.xz) | Delete the extracted directory.                                                                      |
