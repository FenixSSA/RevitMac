# RevitMac

**Experimental Autodesk Revit compatibility research for Apple Silicon Macs using Wine and DXMT.**

RevitMac explores running the Windows edition of Autodesk Revit directly on macOS through an open-source compatibility layer, without a Windows virtual machine. This repository contains build and setup scripts, compatibility patches, small diagnostic programs, and reproducible research notes. It is an independent project, not a native port or an official Autodesk product.

> **Early research preview.** The public revision establishes a working startup, licensed sign-in, sample-model opening, and basic 3D rendering. Full interactive editing, performance, add-in compatibility, and production reliability are not established by this revision. Do not use this setup as your only copy of important project data.

## What has been verified

The published test environment used Apple Silicon, Wine Staging 11.23, DXMT 0.81, and Autodesk Revit 2027.0.4.412. These are observed results from that environment, not a guarantee for every Mac or Revit version.

| Area | Publicly verified result |
| --- | --- |
| Startup and sign-in | Revit starts and the official Autodesk browser sign-in completes. The owner’s valid user licence is recognized after relaunch. |
| Installer compatibility | Wine compatibility improvements were made for signed ADIX/MSIX packages, installer services, and Windows PowerShell components. Signature verification remains in effect. |
| Display and text | DirectWrite, FreeType, DirectComposition, and DXMT tests address missing ribbon text and presentation failures. |
| Sample model | Autodesk's Pacific Continental Residence sample opened; a sheet rendered, the 3D view activated, and a 1200 × 843 image was exported with geometry. |
| Interface language | Russian UI, templates, and libraries from the official installer were tested. |

Known limitations in the public baseline include unstable interactive drawing, incomplete WebView2 panels (Home and Project Browser), and incomplete acceptance tests for element creation, undo/save/reopen, and Revit Server. See the [verification log](docs/results.md) rather than treating this as a complete or supported production setup.

## Research milestones

| Milestone | Reference |
| --- | --- |
| Isolated Wine prefixes and a baseline macOS runtime | [Wine port and sign-in bridge](docs/wine-port.md) |
| .NET, Direct3D 11, and installer probes | [Research](docs/research.md) |
| ADIX signed-package support and verification | [P7X verification](docs/p7x.md) |
| Native Wine build and services | [Wine implementation](docs/native-wine.md) |
| Windows PowerShell installer compatibility | [PowerShell notes](docs/powershell.md) |
| Official sign-in, ribbon text, and 3D rendering | [Verification log](docs/results.md) |

The original 16-commit development chronology is preserved in the [Russian research README](README.ru.md), with links to the commits and the limitations recorded at that time.

## Reproduce the research

This is a source repository, not a ready-to-install application. Start with the [research notes](docs/research.md) and [acceptance plan](docs/superpowers/plans/2026-12-24-revit-wine.md) before running any scripts. The exact environment, prerequisites, and historical installation steps are in the [original instructions](README.ru.md#повторить-проверку) and the [verification log](docs/results.md).

Prerequisites include an Apple Silicon Mac, a supported macOS environment for the selected Wine runtime, the appropriate command-line build tools, the Wine runtime and its third-party dependencies, and a legally obtained Revit installer with a valid Autodesk entitlement. Additional prerequisites depend on the selected experiment.

1. Obtain the appropriate runtime from the [Wine Staging for macOS releases](https://github.com/Gcenx/macOS_Wine_builds/releases/tag/11.23), using the documented local runtime directory or the `REVITMAC_STAGING_WINE` environment variable.
2. Create a separate experimental Wine prefix: `./scripts/wine-run.sh staging wineboot.exe -i`.
3. Obtain the installer directly from Autodesk via your eligible account and follow the documented installation and compatibility steps. Review the [installer notes](docs/native-wine.md) before starting any installation.
4. Test with a disposable sample or copy; keep production files, central models, and existing Windows installations unchanged.

The project's `local/` directory is intentionally excluded from version control. Place downloaded media, Wine prefixes, third-party runtimes, build outputs, credentials and private diagnostics outside versioned files, and do not submit them in issues or pull requests.

## Repository layout

| Path | Contents |
| --- | --- |
| `scripts/` | Shell scripts for an isolated research environment and repeatable setup |
| `patches/` | Source patches against specific Wine versions |
| `probes/` | Small diagnostics for Windows APIs, graphics, and installer compatibility |
| `macos/` | Native macOS components, including the browser sign-in bridge |
| `docs/` | Technical research and historical verification records |
| `local/` | Local-only media, runtimes, prefixes, builds, and diagnostics (ignored) |

## Contributing

Focused compatibility reports and small, reproducible patches are welcome. Include the Wine, DXMT, macOS and Revit versions, the observed and expected behavior, and a minimal reproduction. Share only sanitized logs and public or synthetic test data. Never include Autodesk credentials, access tokens, entitlement data, keys, proprietary binary files, or confidential project models.

## Licensing and third-party software

Copyright © 2026 FenixSSA and contributors.

Original RevitMac code and documentation are provided under the [Apache License 2.0](LICENSE). Wine-derived patches in `patches/` remain under [LGPL-2.1-or-later](LICENSES/LGPL-2.1-or-later.txt). Existing third-party notices and applicable upstream terms take precedence for their respective material. See [NOTICE](NOTICE) for source and licence attribution.

RevitMac does not contain or distribute Autodesk Revit, Autodesk proprietary components, Windows installation media, or activation material. Obtain Autodesk software lawfully from Autodesk and use a valid licence. The project does not bypass Autodesk activation or signature verification. Autodesk and Revit are trademarks of their respective owners; this repository is not affiliated with or endorsed by Autodesk.

Wine and DXMT are independently developed projects. Their use, modification, and any redistribution remain subject to their applicable licences.
