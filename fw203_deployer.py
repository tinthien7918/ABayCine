"""
ABayCine — Sony ILCE-7C FW 2.03 (39119_08.2026013101) Deployer
Supports:
  1. RAM Preview (0 bytes written to Flash)
  2. Auto-Boot Install (with zvc_fl4_fw203.ko + CineA7C_v3.mod)
  3. 100% Stock Restore
"""
from __future__ import annotations

import base64
import hashlib
import os
import sys
import time
from pathlib import Path
from typing import Callable

FW203_VERSION = "39119_08.2026013101"
SONY_VID = 0x054C
PID_MSC = 0x0D29
PID_SERVICE = 0x0336

# Opt-in community modules. Core files + CineA7C_v3.mod are always deployed.
OPTIONAL_MODS: tuple[str, ...] = (
    "MenuA7C2.mod",
    "MenuTouchFull.mod",
    "ScreenCal.mod",
    "SoftSkinMenu.mod",
    "ShutterSound.mod",
    "AspectCrop.mod",
)


def resource_dir() -> Path:
    if getattr(sys, "frozen", False) and hasattr(sys, "_MEIPASS"):
        return Path(sys._MEIPASS)  # type: ignore[attr-defined]
    return Path(__file__).resolve().parent


def _get_usb_backend():
    """Return an explicit libusb1 backend from libusb_package and expose its DLL dir on Windows."""
    try:
        import libusb_package  # type: ignore
        lib_path = libusb_package.get_library_path()
        if lib_path:
            lib_dir = str(Path(lib_path).resolve().parent)
            if lib_dir not in os.environ.get("PATH", ""):
                os.environ["PATH"] = lib_dir + os.pathsep + os.environ.get("PATH", "")
            if hasattr(os, "add_dll_directory"):
                try:
                    os.add_dll_directory(lib_dir)
                except OSError:
                    pass
        return libusb_package.get_libusb1_backend()
    except Exception:
        return None


def check_camera_usb() -> dict:
    """Detect Sony ILCE-7C over USB (Mass Storage 0x0D29 or Service Mode 0x0336)."""
    try:
        import usb.core
        backend = _get_usb_backend()
        dev = usb.core.find(idVendor=SONY_VID, idProduct=PID_MSC, backend=backend)
        if dev is not None:
            return {
                "connected": True,
                "pid": "0x0D29",
                "mode": "Mass Storage",
                "ready": True,
            }
        dev = usb.core.find(idVendor=SONY_VID, idProduct=PID_SERVICE, backend=backend)
        if dev is not None:
            return {
                "connected": True,
                "pid": "0x0336",
                "mode": "Service Mode",
                "ready": True,
            }
        return {"connected": False, "pid": "", "mode": "Disconnected", "ready": False}
    except Exception as exc:
        return {"connected": False, "pid": "", "mode": f"USB Error: {exc}", "ready": False}


class CamTransport:
    """Thin wrapper over bundled fw203_vendor/cam.py."""

    def __init__(self, log_fn: Callable[[str], None] | None = None) -> None:
        _get_usb_backend()
        if log_fn:
            log_fn(
                "Connecting to α7C (054C:0D29 -> Service Mode 054C:0336; "
                "if this waits, bind Zadig WinUSB/libusb-win32 to BOTH 'ILCE-7C' and 'Sony USB Device')..."
            )
        vendor_dir = resource_dir() / "vendor"
        os.environ["PMCA_ROOT"] = str(vendor_dir)
        if str(vendor_dir) not in sys.path:
            sys.path.insert(0, str(vendor_dir))
        import cam  # type: ignore
        import jiritsu_lib as jl  # type: ignore
        self._cam = cam
        self.reset_conn()
        try:
            self._cam.C()
        except SystemExit as exc:
            err = getattr(jl, "LAST_ERROR", "") or str(exc)
            if sys.platform == "darwin":
                raise RuntimeError(
                    f"macOS USB connect failed ({err}). "
                    "Make sure ABayCine is fully Quit, then launch with sudo in Terminal: "
                    "sudo /Applications/ABayCine.app/Contents/MacOS/ABayCine"
                ) from None
            raise RuntimeError(f"USB connect failed: {err}") from None

    def reset_conn(self) -> None:
        """Release any stale cached USB handle so replugging works without restarting the app."""
        try:
            old = getattr(self._cam, "_conn", None)
            if old is not None:
                try:
                    old.stop()
                except Exception:
                    pass
        except Exception:
            pass
        try:
            self._cam._conn = None
        except Exception:
            pass

    def run_sh(self, cmd: str) -> tuple[int, str]:
        try:
            res = self._cam.sh(cmd)
        except Exception:
            self._cam._reconnect()
            res = self._cam.sh(cmd)
        if isinstance(res, tuple):
            return (int(res[0]), str(res[1] or ""))
        return (0, str(res or ""))

    def write_file(self, remote_path: str, data: bytes) -> str:
        """Upload file cleanly and return its remote md5sum hex string."""
        # Fast path for files <= 32 KiB: native USB FileControl binary write
        if len(data) <= 32768:
            try:
                resp, _ = self._cam.write(remote_path, data)
                if resp == 1:
                    rc, out = self.run_sh(f"busybox md5sum {remote_path}")
                    return out.strip().split()[0] if (rc == 0 and out.strip()) else ""
            except Exception:
                pass
        # Fast chunked base64 (16 KiB per shell call — 4x faster than 4 KiB, well under 64 KiB USB limit)
        b64 = base64.b64encode(data).decode("ascii")
        chunk_sz = 16384
        chunks = [b64[i : i + chunk_sz] for i in range(0, len(b64), chunk_sz)] or [""]
        last_out = ""
        for idx, chunk in enumerate(chunks):
            redir = ">" if idx == 0 else ">>"
            if idx == len(chunks) - 1:
                rc, last_out = self.run_sh(
                    f"printf '%s' '{chunk}' | busybox base64 -d {redir} {remote_path} && busybox md5sum {remote_path}"
                )
                return last_out.strip().split()[0] if (rc == 0 and last_out.strip()) else ""
            self.run_sh(f"printf '%s' '{chunk}' | busybox base64 -d {redir} {remote_path}")
        return ""

    def read_file(self, remote_path: str) -> bytes:
        res = self._cam.read(remote_path)
        data = res[1] if isinstance(res, tuple) else res
        if data:
            return data if isinstance(data, bytes) else str(data).encode("latin1")
        _, out = self.run_sh(f"cat {remote_path}")
        return out.encode("latin1")


class FW203Deployer:
    def __init__(self, log_fn: Callable[[str], None] | None = None) -> None:
        self.payload_dir = resource_dir() / "payload"
        self.log = log_fn or (lambda _msg: None)
        self.tr = CamTransport(log_fn=self.log)

    def verify_fw203(self) -> str:
        raw = self.tr.read_file("/version.txt").decode("ascii", errors="ignore")
        lines = [ln.strip() for ln in raw.splitlines() if ln.strip() and not ln.strip().startswith("ERROR: ld.so:")]
        ver = lines[-1] if lines else raw.strip()
        if ver != FW203_VERSION:
            raise RuntimeError(
                f"Only Sony a7C FW 2.03 ({FW203_VERSION}) is supported. Detected: {ver or 'Unknown'}"
            )
        return ver

    def _write_checked(self, remote_path: str, data: bytes) -> None:
        expected = hashlib.md5(data).hexdigest()
        actual = self.tr.write_file(remote_path, data)
        if actual != expected:
            rc, out = self.tr.run_sh(f"busybox md5sum {remote_path}")
            actual = out.strip().split()[0] if (rc == 0 and out.strip()) else ""
            if actual != expected:
                raise RuntimeError(f"MD5 mismatch at {remote_path}: {actual} != {expected}")

    def _ensure_tmp_bt(self) -> None:
        self.tr.run_sh("mkdir -p /tmp_bt /tmp_bt/mlv2 /tmp_bt/mods")
        _, out = self.tr.run_sh("mount | grep /tmp_bt || true")
        if "/tmp_bt" not in out:
            self.tr.run_sh("mount -t tmpfs -o size=32M tmpfs /tmp_bt")
            self.tr.run_sh("mkdir -p /tmp_bt/mlv2 /tmp_bt/mods")

    @staticmethod
    def _resolve_optional_mods(selected_mods: list[str] | None) -> list[str]:
        """Return the canonical optional .mod names selected by the user.

        None means the legacy/full selection (all 6 optional modules).
        Unknown names are ignored; values may be given with or without '.mod'.
        """
        if selected_mods is None:
            return list(OPTIONAL_MODS)
        by_lower = {m.lower(): m for m in OPTIONAL_MODS}
        wanted: set[str] = set()
        for raw in selected_mods:
            name = Path(str(raw)).name.strip()
            if not name:
                continue
            if not name.lower().endswith(".mod"):
                name += ".mod"
            canonical = by_lower.get(name.lower())
            if canonical:
                wanted.add(canonical)
        return [m for m in OPTIONAL_MODS if m in wanted]

    def _cleanup_unselected_mods(self, remote_mods_dir: str, selected: list[str]) -> None:
        """Remove optional .mod files that are not in the current selection."""
        unselected = [m for m in OPTIONAL_MODS if m not in selected]
        if not unselected:
            return
        paths = " ".join(f"{remote_mods_dir}/{m}" for m in unselected)
        self.log(f"Removing unselected optional mods: {', '.join(unselected)}")
        self.tr.run_sh(f"busybox rm -f {paths}")

    def _resolve_cine_mod(self, camera_lang: str | None) -> str:
        """Select pre-compiled on-camera Language Pack (.mod) before deploy (zero camera RAM overhead)."""
        code = str(camera_lang or "en").strip().lower()
        if code in ("vi", "zh"):
            cand = f"CineA7C_v3_{code}.mod"
            if (self.payload_dir / cand).is_file():
                return cand
        return "CineA7C_v3.mod"

    def _resolve_optional_local_mod(self, mod_name: str, camera_lang: str | None) -> str:
        """Resolve localized MenuA7C2 (.mod) when VI/ZH Language Pack is selected."""
        if mod_name == "MenuA7C2.mod":
            code = str(camera_lang or "en").strip().lower()
            if code in ("vi", "zh"):
                cand = f"MenuA7C2_{code}.mod"
                if (self.payload_dir / cand).is_file():
                    return cand
        return mod_name

    def _check_battery_safe(self, min_pct: int = 30) -> None:
        """Abort Auto-Boot flash if camera reports battery < min_pct% (when sysfs is readable)."""
        _, out = self.tr.run_sh(
            "for f in /sys/class/power_supply/*/capacity; do "
            "[ -r \"$f\" ] && cat \"$f\" && break; done 2>/dev/null || true"
        )
        txt = (out or "").strip()
        if txt.isdigit():
            pct = int(txt)
            self.log(f"Camera battery check: {pct}% (minimum {min_pct}% required for Auto-Boot)")
            if pct < min_pct:
                raise RuntimeError(
                    f"Battery too low ({pct}% < {min_pct}%). Charge battery before installing Auto-Boot!"
                )

    def deploy_ram_preview(self, selected_mods: list[str] | None = None, camera_lang: str = "en") -> str:
        selected = self._resolve_optional_mods(selected_mods)
        cine_mod = self._resolve_cine_mod(camera_lang)
        self.log(f"Verifying Sony a7C FW 2.03... (Camera UI Pack: {cine_mod})")
        self.verify_fw203()
        self._ensure_tmp_bt()

        self._cleanup_unselected_mods("/tmp_bt/mods", selected)

        files = [
            ("core.bin", "/tmp_bt/mlv2/core.bin"),
            ("mlv2.req", "/tmp_bt/mlv2.req"),
            ("mlv2_guard_compact.elf", "/tmp_bt/mlv2_guard"),
            ("zvc_fl4_fw203.ko", "/tmp_bt/zvc_fl4.ko"),
            ("cine_venc_fw203.ko", "/tmp_bt/cine_venc.ko"),
        ]
        for mod_name in selected:
            local_mod = self._resolve_optional_local_mod(mod_name, camera_lang)
            files.append((local_mod, f"/tmp_bt/mods/{mod_name}"))
        if "ShutterSound.mod" in selected and (self.payload_dir / "ss_custom1.bin").exists():
            files.append(("ss_custom1.bin", "/tmp_bt/mods/ss_custom1.bin"))
        files.append((cine_mod, "/tmp_bt/mods/CineA7C_v3.mod"))

        self.log(
            "Optional mods: "
            + (", ".join(selected) if selected else "none (core + CineA7C only)")
        )
        for local_name, remote_path in files:
            self.log(f"Uploading {local_name} -> {remote_path}...")
            data = (self.payload_dir / local_name).read_bytes()
            self._write_checked(remote_path, data)

        self.tr.run_sh("busybox chmod 700 /tmp_bt/mlv2_guard")

        self.log("Loading color LUT driver zvc_fl4.ko (CPU 0)...")
        ins_rc, ins_out = self.tr.run_sh(
            "(grep -q '^zvc_fl4 ' /proc/modules || busybox taskset 0x1 insmod /tmp_bt/zvc_fl4.ko) 2>&1; echo RC=$?"
        )
        if ins_rc != 0 or "RC=0" not in ins_out:
            raise RuntimeError(f"Failed to load zvc_fl4_fw203.ko: {ins_out}")

        self.log("Loading VENC Bitrate/4:2:2 driver cine_venc.ko (CPU 0)...")
        v_rc, v_out = self.tr.run_sh(
            "(grep -q '^cine_venc ' /proc/modules || busybox taskset 0x1 insmod /tmp_bt/cine_venc.ko) 2>&1; echo RC=$?"
        )
        if v_rc != 0 or "RC=0" not in v_out:
            self.log(f"Warning cine_venc.ko: {v_out.strip()}")
        else:
            self.log("cine_venc.ko ready (/proc/cine_venc)!")

        self.log("Checking mlv2_guard state...")
        time.sleep(0.3)
        _, chk_out = self.tr.run_sh("/tmp_bt/mlv2_guard check /tmp_bt/mlv2.req 2>&1")
        if "not found" in chk_out.lower():
            raise RuntimeError(
                "Camera rebooted mid-deploy (/tmp_bt RAM wiped). "
                "Unplug USB -> Power ON to Live View 3s -> Plug USB -> Click Deploy again!"
            )
        if "MLV2_RESULT=0" not in chk_out:
            time.sleep(0.6)
            _, chk_out = self.tr.run_sh("/tmp_bt/mlv2_guard check /tmp_bt/mlv2.req 2>&1")
        if "MLV2_RESULT=0" not in chk_out:
            raise RuntimeError(f"mlv2_guard check failed: {chk_out}")

        if "STATE hooks=stock" in chk_out:
            self.log("Injecting mlv2 into im.elf (install)...")
            time.sleep(0.5)
            self.tr.run_sh(
                "busybox rm -f /tmp_bt/mlv2_install.rc /tmp_bt/mlv2_install.log; "
                "(exec </dev/null >/dev/null 2>&1 3>&- 4>&- 5>&- 6>&- 7>&- 8>&- 9>&-; "
                "sleep 1; /tmp_bt/mlv2_guard install /tmp_bt/mlv2.req > /tmp_bt/mlv2_install.log 2>&1; "
                "echo $? > /tmp_bt/mlv2_install.rc) &"
            )
            deadline = time.monotonic() + 90.0
            rc_text = ""
            while time.monotonic() < deadline:
                time.sleep(3.0)
                _, out = self.tr.run_sh("cat /tmp_bt/mlv2_install.rc 2>/dev/null || true")
                if out.strip().isdigit():
                    rc_text = out.strip()
                    break
            if rc_text != "0":
                _, log_out = self.tr.run_sh("cat /tmp_bt/mlv2_install.log 2>/dev/null || true")
                raise RuntimeError(f"mlv2_guard install failed (rc={rc_text or 'timeout'}): {log_out}")
        else:
            self.log("mlv2 already active, hot-reloading CineA7C_v3.mod...")
            self._write_checked("/tmp_bt/mlv2/reload", b"CineA7C_v3.mod\n")

        return (
            "Pure-RAM deploy complete! Unplug USB cable -> press MENU once on camera "
            "(to initialize Tab 7 Mods) -> then press Trash/C anytime!"
        )

    def install_ram(self) -> str:
        """Backward-compatible alias for deploy_ram_preview() (all optional mods)."""
        return self.deploy_ram_preview(None)

    def install_autoboot(self, selected_mods: list[str] | None = None, camera_lang: str = "en") -> str:
        selected = self._resolve_optional_mods(selected_mods)
        cine_mod = self._resolve_cine_mod(camera_lang)
        self.log(f"Verifying Sony a7C FW 2.03... (Camera UI Pack: {cine_mod})")
        self.verify_fw203()
        self._check_battery_safe(30)
        self._ensure_tmp_bt()
        self.tr.run_sh("busybox rm -f /tmp_bt/mods/MenuA7C2.mod")

        self.tr.run_sh(
            "mkdir -p /setting/a7c_boot /setting/a7c_boot/sd/a7c_boot /setting/a7c_boot/sd/mods; "
            "rm -f /setting/a7c_boot/boot.guard"
        )
        self._cleanup_unselected_mods("/setting/a7c_boot/sd/mods", selected)

        files = [
            ("a7c_preload.so", "/setting/a7c_boot/a7c_preload.so", "644"),
            ("a7c_bootd.elf", "/setting/a7c_boot/a7c_bootd.elf", "755"),
            ("core.bin", "/setting/a7c_boot/sd/a7c_boot/core.bin", "644"),
            ("mlv2.req", "/setting/a7c_boot/sd/a7c_boot/mlv2.req", "644"),
            ("mlv2_guard_compact.elf", "/setting/a7c_boot/sd/a7c_boot/mlv2_guard", "755"),
            ("zvc_fl4_fw203.ko", "/setting/a7c_boot/sd/a7c_boot/zvc_fl4.ko", "644"),
            ("cine_venc_fw203.ko", "/setting/a7c_boot/sd/a7c_boot/cine_venc.ko", "644"),
        ]
        for mod_name in selected:
            local_mod = self._resolve_optional_local_mod(mod_name, camera_lang)
            files.append((local_mod, f"/setting/a7c_boot/sd/mods/{mod_name}", "644"))
        if "ShutterSound.mod" in selected and (self.payload_dir / "ss_custom1.bin").exists():
            files.append(("ss_custom1.bin", "/setting/a7c_boot/sd/mods/ss_custom1.bin", "644"))
        files.append((cine_mod, "/setting/a7c_boot/sd/mods/CineA7C_v3.mod", "644"))

        self.log(
            "Optional mods: "
            + (", ".join(selected) if selected else "none (core + CineA7C only)")
        )
        for local_name, remote_path, mode in files:
            self.log(f"Writing {local_name} -> {remote_path}...")
            data = (self.payload_dir / local_name).read_bytes()
            self._write_checked(remote_path, data)
            self.tr.run_sh(f"chmod {mode} {remote_path}")

        self.log("Backing up /etc/ld.so.preload and atomically activating ABayCine entry...")
        self.tr.run_sh(
            "if [ -f /etc/ld.so.preload ] && [ ! -f /setting/a7c_boot/ld.so.preload.orig ]; then "
            "cp -f /etc/ld.so.preload /setting/a7c_boot/ld.so.preload.orig; fi; "
            "( [ -f /etc/ld.so.preload ] && grep -v '/setting/a7c_boot/a7c_preload.so' /etc/ld.so.preload || true; "
            "printf '/setting/a7c_boot/a7c_preload.so\\n' ) > /etc/ld.so.preload.tmp && "
            "chmod 644 /etc/ld.so.preload.tmp && sync && "
            "mv -f /etc/ld.so.preload.tmp /etc/ld.so.preload && sync"
        )
        _, pchk = self.tr.run_sh("grep -c '/setting/a7c_boot/a7c_preload.so' /etc/ld.so.preload 2>/dev/null || echo 0")
        if pchk.strip() == "0":
            raise RuntimeError("Failed to verify /etc/ld.so.preload activation after Auto-Boot install!")
        return "Auto-Boot install complete (atomic + preload-safe + 2-strike boot.guard)! Power off and pull battery for 5s."

    def restore_stock(self) -> str:
        self.log("Verifying Sony a7C FW 2.03...")
        self.verify_fw203()
        self.log("Surgically removing ABayCine entry from /etc/ld.so.preload and cleaning /setting/a7c_boot...")
        self.tr.run_sh(
            "if [ -f /etc/ld.so.preload ]; then "
            "grep -v '/setting/a7c_boot/a7c_preload.so' /etc/ld.so.preload > /etc/ld.so.preload.tmp || true; "
            "if [ -s /etc/ld.so.preload.tmp ]; then "
            "chmod 644 /etc/ld.so.preload.tmp && mv -f /etc/ld.so.preload.tmp /etc/ld.so.preload; "
            "else rm -f /etc/ld.so.preload /etc/ld.so.preload.tmp; fi; "
            "fi; rm -rf /setting/a7c_boot && sync"
        )
        _, chk = self.tr.run_sh("grep -c '/setting/a7c_boot/a7c_preload.so' /etc/ld.so.preload 2>/dev/null || echo 0")
        if chk.strip() != "0":
            raise RuntimeError(f"Failed to verify preload removal: {chk}")
        return "Restored 100% factory stock (verified)! Power off and pull battery for 5s."
