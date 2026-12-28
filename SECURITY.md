# Security & Hardware Safety Policy

## Supported Versions

| Version | Camera / Firmware | Supported |
| :--- | :--- | :---: |
| `v4.8.x` (Pre-release) | Sony ILCE-7C — FW `2.03` (`39119_08.2026013101`) | ✅ |
| `v4.7.x` (Latest Stable) | Sony ILCE-7C — FW `2.03` (`39119_08.2026013101`) | ✅ |
| `< v4.7` | Sony ILCE-7C — FW `2.03` | ❌ |
| Other models / FWs | Any other Sony body or firmware version | ❌ |

## Hardware Safety Principles

- **Pure-RAM Mode (Recommended):** Writes 0 bytes to camera Flash. Pulling the battery for ~5 seconds returns the camera to 100% factory stock.
- **Auto-Boot Mode (Advanced):** Writes only to `/setting/a7c_boot` and surgically appends its entry to `/etc/ld.so.preload` (backing up any existing preload file first and never modifying Sony firmware partitions). Protected by a 2-strike `boot.guard` fuse, `SD:/A7C_OFF` kill-switch, and Battery ≥ 30% check.
- **Recovery / Uninstall:** Reversible via **Restore Stock** in the desktop app (which verifies preload removal) OR directly on-camera via **ABayCine Menu → `5 SYS` → `Uninstall AutoBoot`** (2-tap confirm, no PC required).
- **Soft Skin Note:** Always set `Soft Skin Effect → Off` on camera before restoring stock or pulling the battery.

## Reporting a Safety or Security Issue

If you discover a crash, brick risk, memory corruption, or security vulnerability in ABayCine or its desktop deployer:
- Please open a **GitHub Security Advisory** (Private Vulnerability Reporting) or create a clear bug report in [GitHub Issues](https://github.com/tinthien7918/ABayCine/issues) with your exact firmware version, mode (Pure-RAM vs Auto-Boot), and steps to reproduce.
