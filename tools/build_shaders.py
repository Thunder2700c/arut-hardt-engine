#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Compile GLSL shaders under shaders/ into app/src/main/assets/shaders/*.spv."""

from __future__ import annotations

import argparse
import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SHADER_SRC_DIR = ROOT / "shaders"
SHADER_OUT_DIR = ROOT / "app" / "src" / "main" / "assets" / "shaders"
VALID_EXTS = (".vert", ".frag", ".comp")


def find_compiler() -> tuple[str, list[str]] | None:
    env_compiler = os.environ.get("GLSL_COMPILER")
    if env_compiler and Path(env_compiler).is_file():
        name = Path(env_compiler).name.lower()
        flags = ["-V"] if "glslang" in name else ["--target-env=vulkan1.1"]
        return env_compiler, flags

    glslc = shutil.which("glslc")
    if glslc:
        return glslc, ["--target-env=vulkan1.1"]

    for env_key in ("ANDROID_NDK_HOME", "ANDROID_NDK_ROOT", "NDK_HOME"):
        ndk_dir = os.environ.get(env_key)
        if not ndk_dir:
            continue
        candidate = Path(ndk_dir) / "shader-tools" / "linux-x86_64" / "glslc"
        if candidate.is_file():
            return str(candidate), ["--target-env=vulkan1.1"]

    glslang = shutil.which("glslangValidator")
    if glslang:
        return glslang, ["-V", "--target-env", "vulkan1.1"]

    return None


def collect_shaders() -> list[Path]:
    if not SHADER_SRC_DIR.is_dir():
        raise FileNotFoundError(f"Missing shader directory: {SHADER_SRC_DIR}")
    files = sorted(p for p in SHADER_SRC_DIR.iterdir() if p.is_file() and p.suffix in VALID_EXTS)
    if not files:
        raise RuntimeError(f"No shader sources found in {SHADER_SRC_DIR}")
    return files


def check_sources(files: list[Path]) -> int:
    errors = 0
    for path in files:
        text = path.read_text(encoding="utf-8")
        if "#version 450" not in text:
            print(f"ERROR: {path.relative_to(ROOT)} missing '#version 450'", file=sys.stderr)
            errors += 1
        if "TODO" in text:
            print(f"ERROR: {path.relative_to(ROOT)} contains TODO placeholder", file=sys.stderr)
            errors += 1
    if errors:
        return 1
    print(f"Shader source check passed ({len(files)} files).")
    return 0


def compile_shaders(files: list[Path]) -> int:
    found = find_compiler()
    if not found:
        print(
            "ERROR: Neither glslc nor glslangValidator found. "
            "Set GLSL_COMPILER or ANDROID_NDK_HOME.",
            file=sys.stderr,
        )
        return 1

    compiler, flags = found
    SHADER_OUT_DIR.mkdir(parents=True, exist_ok=True)
    print(f"Using shader compiler: {compiler} {' '.join(flags)}")

    for src in files:
        dst = SHADER_OUT_DIR / f"{src.name}.spv"
        cmd = [compiler, *flags, str(src), "-o", str(dst)]
        result = subprocess.run(cmd, capture_output=True, text=True)
        if result.returncode != 0:
            print(f"ERROR compiling {src.relative_to(ROOT)}:", file=sys.stderr)
            if result.stdout:
                print(result.stdout, file=sys.stderr)
            if result.stderr:
                print(result.stderr, file=sys.stderr)
            return result.returncode
        print(f"  OK  {src.name} -> {dst.relative_to(ROOT)} ({dst.stat().st_size} bytes)")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description="Compile GLSL shaders to Vulkan SPIR-V.")
    parser.add_argument("--check", action="store_true", help="Only validate shader sources.")
    args = parser.parse_args()

    files = collect_shaders()
    rc = check_sources(files)
    if rc != 0 or args.check:
        return rc
    return compile_shaders(files)


if __name__ == "__main__":
    raise SystemExit(main())
