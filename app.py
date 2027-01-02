"""
ABayCine v5.0.0 — Standalone Desktop App for Sony ILCE-7C FW 2.03
"""
from __future__ import annotations

import base64
import json
import os
import re
import shutil
import sys
import urllib.request
import webbrowser
from pathlib import Path
import webview
from fw203_deployer import FW203Deployer, check_camera_usb, resource_dir
import lut_studio

APP_VERSION = "v5.0.0"
RELEASES_URL = "https://github.com/tinthien7918/ABayCine/releases/latest"


class Api:
    def __init__(self) -> None:
        self._window: webview.Window | None = None

    def set_window(self, win: webview.Window) -> None:
        self._window = win

    def _log(self, msg: str) -> None:
        if self._window:
            self._window.evaluate_js(f"addLog({json.dumps(str(msg))})")

    def check_usb(self) -> dict:
        return check_camera_usb()

    def install_mod(self, mode: str, selected_mods: list | None = None, camera_lang: str = "en") -> dict:
        if mode == "ram":
            return self.deploy_ram(selected_mods, camera_lang)
        return self.install_autoboot(selected_mods, camera_lang)

    def deploy_ram(self, selected_mods: list | None = None, camera_lang: str = "en") -> dict:
        dep = None
        try:
            dep = FW203Deployer(log_fn=self._log)
            msg = dep.deploy_ram_preview(selected_mods, camera_lang=camera_lang)
            return {"ok": True, "message": msg}
        except Exception as exc:
            self._log(f"ERROR: {exc}")
            return {"ok": False, "message": str(exc)}
        finally:
            if dep is not None:
                dep.tr.reset_conn()

    def install_autoboot(self, selected_mods: list | None = None, camera_lang: str = "en") -> dict:
        dep = None
        try:
            dep = FW203Deployer(log_fn=self._log)
            msg = dep.install_autoboot(selected_mods, camera_lang=camera_lang)
            return {"ok": True, "message": msg}
        except Exception as exc:
            self._log(f"ERROR: {exc}")
            return {"ok": False, "message": str(exc)}
        finally:
            if dep is not None:
                dep.tr.reset_conn()

    def restore_stock(self) -> dict:
        dep = None
        try:
            dep = FW203Deployer(log_fn=self._log)
            msg = dep.restore_stock()
            return {"ok": True, "message": msg}
        except Exception as exc:
            self._log(f"ERROR: {exc}")
            return {"ok": False, "message": str(exc)}
        finally:
            if dep is not None:
                dep.tr.reset_conn()

    # --- Color & LUTs Studio API ---
    def get_builtin_luts(self) -> list:
        return lut_studio.get_builtin_presets()

    def list_sd_drives(self) -> list:
        return lut_studio.list_sd_drives()

    def browse_lut_files(self) -> dict:
        if not self._window:
            return {"ok": False, "error": "Window not ready"}
        try:
            res = self._window.create_file_dialog(
                webview.OPEN_DIALOG,
                allow_multiple=True,
                file_types=("LUT Files (*.cube;*.bin)", "All files (*.*)"),
            )
            if not res:
                return {"ok": True, "looks": []}
            loaded = []
            for fpath in res:
                low = str(fpath).lower()
                if low.endswith(".cube"):
                    loaded.append(lut_studio.parse_cube_file(fpath))
                elif low.endswith(".bin"):
                    loaded.extend(lut_studio.parse_bin_file(fpath))
            return {"ok": True, "looks": loaded}
        except Exception as exc:
            return {"ok": False, "error": str(exc)}

    def _clean_lut_pack_name(self, pack_name: str) -> str:
        raw_name = Path(str(pack_name or "ABAYCINE")).name.strip()
        if raw_name.lower().endswith(".bin"):
            raw_name = raw_name[:-4]
        stem = re.sub(r"[^A-Za-z0-9_-]+", "_", raw_name).strip("_")[:24]
        if not stem:
            stem = "ABAYCINE"
        return f"{stem.upper()}.BIN"

    def push_luts_to_sd(self, looks: list, drive: str, pack_name: str = "ABAYCINE.BIN") -> dict:
        try:
            if not drive:
                return {"ok": False, "error": "Chưa chọn ổ thẻ nhớ SD!"}
            raw = lut_studio.pack_zvlook_bin(looks)
            zvc_dir = Path(drive) / "ZVC"
            zvc_dir.mkdir(parents=True, exist_ok=True)
            fname = self._clean_lut_pack_name(pack_name)
            out_path = zvc_dir / fname
            out_path.write_bytes(raw)
            return {
                "ok": True,
                "path": str(out_path),
                "bytes": len(raw),
                "count": min(len(looks), lut_studio.ZVC_MAX_SLOTS),
            }
        except Exception as exc:
            return {"ok": False, "error": str(exc)}

    def install_56_packs_to_sd(self, sd_root: str) -> dict:
        """Copy all 4 pre-built 56-film-sim ZVLOOK01 packs into <sd_root>/ZVC/."""
        try:
            if not sd_root:
                return {"ok": False, "error": "Chưa chọn ổ thẻ nhớ SD! / No SD drive selected."}
            drive_path = Path(sd_root)
            if not drive_path.exists():
                return {"ok": False, "error": f"SD drive not found: {sd_root}"}
            pack_dir = resource_dir() / "lut_packs_56"
            if not pack_dir.is_dir():
                pack_dir = Path(__file__).resolve().parent / "lut_packs_56"
            if not pack_dir.is_dir():
                return {"ok": False, "error": f"Bundled pack folder missing: {pack_dir}"}
            pack_files = sorted(pack_dir.glob("*.BIN")) or sorted(pack_dir.glob("*.bin"))
            if not pack_files:
                return {"ok": False, "error": f"No .BIN packs found in {pack_dir}"}
            zvc_dir = drive_path / "ZVC"
            zvc_dir.mkdir(parents=True, exist_ok=True)
            copied = []
            total_bytes = 0
            for src in pack_files:
                with src.open("rb") as fh:
                    if fh.read(8) != lut_studio.ZVC_HDR_MAGIC:
                        return {"ok": False, "error": f"Invalid ZVLOOK01 pack: {src.name}"}
                dst = zvc_dir / src.name
                shutil.copy2(src, dst)
                size = dst.stat().st_size
                total_bytes += size
                copied.append({"name": src.name, "bytes": size, "path": str(dst)})
            return {
                "ok": True,
                "path": str(zvc_dir),
                "count": len(copied),
                "bytes": total_bytes,
                "files": copied,
            }
        except Exception as exc:
            return {"ok": False, "error": str(exc)}

    def export_lut_bin(self, looks: list, pack_name: str = "ABAYCINE.BIN") -> dict:
        if not self._window:
            return {"ok": False, "error": "Window not ready"}
        try:
            raw = lut_studio.pack_zvlook_bin(looks)
            fname = self._clean_lut_pack_name(pack_name)
            out = self._window.create_file_dialog(
                webview.SAVE_DIALOG,
                save_filename=fname,
                file_types=("ZVLOOK01 Pack (*.bin)",),
            )
            if not out:
                return {"ok": True, "cancelled": True}
            out_path = Path(out[0] if isinstance(out, (list, tuple)) else out)
            out_path.write_bytes(raw)
            return {"ok": True, "path": str(out_path), "bytes": len(raw)}
        except Exception as exc:
            return {"ok": False, "error": str(exc)}

    # --- Shutter Sound Studio API (Sony SDS ADPCM -> SD:/SOUNDS/*.bin) ---
    def _clean_sound_name(self, filename: str) -> str:
        name = re.sub(r"[^A-Za-z0-9_.-]+", "_", Path(filename or "01_shutter.bin").name).strip("_")
        if not name:
            name = "01_shutter.bin"
        if not name.lower().endswith(".bin"):
            name += ".bin"
        return name

    def push_sound_to_sd(self, b64_data: str, drive: str, filename: str = "01_shutter.bin") -> dict:
        try:
            if not drive:
                return {"ok": False, "error": "No SD drive selected."}
            raw = base64.b64decode(b64_data)
            if not raw or len(raw) > 0x7300:
                return {"ok": False, "error": f"Invalid SDS size ({len(raw)} B, max 29440 B)."}
            snd_dir = Path(drive) / "SOUNDS"
            snd_dir.mkdir(parents=True, exist_ok=True)
            out_path = snd_dir / self._clean_sound_name(filename)
            out_path.write_bytes(raw)
            return {"ok": True, "path": str(out_path), "bytes": len(raw)}
        except Exception as exc:
            return {"ok": False, "error": str(exc)}

    def export_sound_bin(self, b64_data: str, filename: str = "01_shutter.bin") -> dict:
        if not self._window:
            return {"ok": False, "error": "Window not ready"}
        try:
            raw = base64.b64decode(b64_data)
            fname = self._clean_sound_name(filename)
            out = self._window.create_file_dialog(
                webview.SAVE_DIALOG,
                save_filename=fname,
                file_types=("Sony SDS Sound (*.bin)",),
            )
            if not out:
                return {"ok": True, "cancelled": True}
            out_path = Path(out[0] if isinstance(out, (list, tuple)) else out)
            out_path.write_bytes(raw)
            return {"ok": True, "path": str(out_path), "bytes": len(raw)}
        except Exception as exc:
            return {"ok": False, "error": str(exc)}


    def check_update(self) -> dict:
        """Check latest release tag via Shields.io JSON (avoids GitHub 60/hr IP rate limit)."""
        try:
            req = urllib.request.Request(
                "https://img.shields.io/github/v/release/tinthien7918/ABayCine.json",
                headers={"User-Agent": f"ABayCine/{APP_VERSION}"},
            )
            with urllib.request.urlopen(req, timeout=5) as resp:
                data = json.loads(resp.read().decode("utf-8", errors="ignore"))
            latest = str(data.get("value", "")).strip()
            if not latest or latest.lower() in ("invalid", "not found"):
                return {"ok": False, "current": APP_VERSION}

            def _ver_tuple(s: str) -> tuple[int, ...]:
                nums = re.findall(r"\d+", s)
                return tuple(int(x) for x in nums[:4]) if nums else (0,)

            has_update = _ver_tuple(latest) > _ver_tuple(APP_VERSION)
            return {
                "ok": True,
                "current": APP_VERSION,
                "latest": latest,
                "has_update": has_update,
                "url": RELEASES_URL,
            }
        except Exception as exc:
            return {"ok": False, "current": APP_VERSION, "error": str(exc)}

    def open_url(self, url: str) -> dict:
        if isinstance(url, str) and url.startswith("https://"):
            webbrowser.open(url)
            return {"ok": True}
        return {"ok": False}


def _set_macos_dock_icon() -> None:
    if sys.platform != "darwin" or getattr(sys, "frozen", False):
        return
    icon_path = resource_dir() / "ui" / "abaycine.icns"
    if not icon_path.is_file():
        return
    try:
        from AppKit import NSApplication, NSImage  # type: ignore

        ns_img = NSImage.alloc().initWithContentsOfFile_(str(icon_path))
        if ns_img is not None and ns_img.isValid():
            NSApplication.sharedApplication().setApplicationIconImage_(ns_img)
    except Exception:
        pass


def main() -> None:
    _set_macos_dock_icon()
    api = Api()
    ui_path = resource_dir() / "ui" / "index.html"
    win = webview.create_window(
        "ABayCine v5.0.0 — Sony α7C Cinema Suite",
        url=ui_path.as_uri(),
        js_api=api,
        width=960,
        height=740,
        resizable=True,
        background_color="#0b0e14",
    )
    api.set_window(win)
    win.events.closed += lambda: os._exit(0)
    webview.start()
    os._exit(0)


if __name__ == "__main__":
    main()
