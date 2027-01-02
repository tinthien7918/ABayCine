#!/usr/bin/env python3
"""
Build CineA7C_v3.mod (SMOD v2 Freestanding Thumb) for Sony ILCE-7C FW 2.03.
Output: G:\BUILD LẠI A7C CINE PROJ\build\CineA7C_v3.mod
"""
from __future__ import annotations

import hashlib
import os
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
_mlv2_env = os.environ.get("MLV2_DIR", "").strip()
if _mlv2_env:
    MLV2_DIR = Path(_mlv2_env)
else:
    MLV2_DIR = HERE.parent / "legacy_src" / "fw202_src" / "mlv2"
if not (MLV2_DIR / "pack_smod.py").is_file():
    raise SystemExit(
        f"ERROR: mlv2 SDK not found at {MLV2_DIR}. "
        "Set MLV2_DIR env var to your mlv2 directory (containing mod_v2.ld and pack_smod.py)."
    )
RELOC_LAYOUT = HERE / "include" / "reference_layout_ilce7c.txt"

OUT_DIR = HERE / "build"
WORK_DIR = OUT_DIR / "_work"


def find_toolchain() -> tuple[str, str, str]:
    tc_env = os.environ.get("ARM_GCC_BIN", "").strip()
    candidates: list[Path] = []
    if tc_env:
        candidates.append(Path(tc_env))
    candidates.extend([
        HERE.parent / "legacy_src" / "toolchain",
        MLV2_DIR.parent.parent / "toolchain",
    ])
    for c in candidates:
        if (c / "arm-none-eabi-gcc.exe").is_file():
            return (str(c / "arm-none-eabi-gcc.exe"),
                    str(c / "arm-none-eabi-ld.exe"),
                    str(c / "arm-none-eabi-readelf.exe"))
        if c.is_dir():
            for match in c.rglob("arm-none-eabi-gcc.exe"):
                b = match.parent
                return (str(b / "arm-none-eabi-gcc.exe"),
                        str(b / "arm-none-eabi-ld.exe"),
                        str(b / "arm-none-eabi-readelf.exe"))
    which_gcc = shutil.which("arm-none-eabi-gcc")
    if which_gcc:
        b = Path(which_gcc).resolve().parent
        return (str(b / "arm-none-eabi-gcc.exe"),
                str(b / "arm-none-eabi-ld.exe"),
                str(b / "arm-none-eabi-readelf.exe"))
    raise SystemExit("ERROR: arm-none-eabi-gcc not found. Set ARM_GCC_BIN.")


CC, LD, READELF = find_toolchain()


def run(cmd: list[str], cwd: Path | None = None) -> str:
    print("+", " ".join(cmd), flush=True)
    r = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True)
    if r.stdout:
        print(r.stdout.strip())
    if r.returncode != 0:
        if r.stderr:
            print(r.stderr.strip(), file=sys.stderr)
        raise SystemExit(r.returncode)
    return r.stdout


def check_relocs(obj_rel: str) -> None:
    rel = run([READELF, "-rW", obj_rel], cwd=HERE)
    for bad in ("R_ARM_ABS32", "R_ARM_GOT", "R_ARM_TARGET1", "R_ARM_PLT32", "R_ARM_JUMP_SLOT", "R_ARM_GLOB_DAT"):
        if bad in rel:
            raise SystemExit(f"ERROR: {obj_rel} contains forbidden relocation {bad}")


def build_one(lang: str) -> Path:
    work = OUT_DIR / f"_work_{lang}"
    shutil.rmtree(work, ignore_errors=True)
    work.mkdir(parents=True, exist_ok=True)

    cflags = [
        "-mthumb", "-mcpu=cortex-a5", "-mfpu=vfpv3-d16", "-mfloat-abi=softfp",
        "-Os", "-ffreestanding", "-fno-builtin", "-nostdlib", "-nostartfiles",
        "-fno-stack-protector", "-fomit-frame-pointer",
        "-fpie", "-fvisibility=hidden",
        "-Wall", "-Wextra", "-Werror", "-Wno-unused-parameter",
        "-DA7C_FW_203=1",
        "-Iinclude",
        f"-I{MLV2_DIR}",
    ]
    if lang == "vi":
        cflags.append("-DCINE_LANG_VI=1")
    elif lang == "zh":
        cflags.append("-DCINE_LANG_ZH=1")

    c_files = ["ui_cine.c", "cine_telemetry.c", "cine_falsecolor.c", "cine_anamorphic.c", "cine_ogtag.c", "cine_rlcd60.c", "cine_focus.c", "cine_sound.c", "cine_menu.c", "cine_lookpicker.c", "cine_double.c", "main.c"]
    objs: list[str] = []
    for cf in c_files:
        obj_rel = f"build/_work_{lang}/{Path(cf).stem}.o"
        run([CC, *cflags, "-c", f"src/{cf}", "-o", obj_rel], cwd=HERE)
        check_relocs(obj_rel)
        objs.append(obj_rel)

    s_obj_rel = f"build/_work_{lang}/cine_trampoline.o"
    run([CC, *cflags, "-c", "src/cine_trampoline.S", "-o", s_obj_rel], cwd=HERE)
    check_relocs(s_obj_rel)
    objs.append(s_obj_rel)

    libgcc = run([CC, "-mthumb", "-mcpu=cortex-a5", "-mfpu=vfpv3-d16", "-mfloat-abi=softfp", "-print-libgcc-file-name"], cwd=HERE).strip()
    elf_rel = f"build/_work_{lang}/cine_a7c_v3.elf"
    run([LD, "--build-id=none", "-T", str(MLV2_DIR / "mod_v2.ld"), *objs, libgcc, "-o", elf_rel], cwd=HERE)

    out_name = "CineA7C_v3.mod" if lang == "en" else f"CineA7C_v3_{lang}.mod"
    out_mod = OUT_DIR / out_name
    run([
        sys.executable, str(MLV2_DIR / "pack_smod.py"),
        "--elf", elf_rel,
        "--name", "CineA7C v3",
        "--on", "cine_life",
        "--off", "cine_life",
        "--auto-on",
        "--bss", "98304",
        "--data-symbol", "cine_lut56_pkts",
        "--data-symbol", "dbl_jpg_qt",
        "--data-symbol", "fc_pal_data",
        "--hook", "0x065a1894:2de9f04184b0044602af0846:cine_event_push_trampoline",
        "--reloc-layout", "include/reference_layout_ilce7c.txt",
        "--out", f"build/{out_name}",
    ], cwd=HERE)

    digest = hashlib.sha256(out_mod.read_bytes()).hexdigest()[:16]
    print(f"\nBUILD OK [{lang.upper()}]: {out_mod} ({out_mod.stat().st_size} bytes, sha256={digest}...)")
    return out_mod


def main() -> None:
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    args = sys.argv[1:]
    if "--all-langs" in args:
        langs = ["en", "vi", "zh"]
    elif "--lang" in args:
        idx = args.index("--lang")
        langs = [args[idx + 1].lower()]
    else:
        langs = ["en"]
    for lang in langs:
        build_one(lang)


if __name__ == "__main__":
    main()
