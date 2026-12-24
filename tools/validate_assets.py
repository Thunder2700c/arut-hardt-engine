#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Validate control schemas, shader presence, modular file sizes, and zero TODO stubs."""

from __future__ import annotations

import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MAX_SOURCE_LINES = 450
REQUIRED_SHADERS = (
    "sky.vert",
    "sky.frag",
    "grid.vert",
    "grid.frag",
    "ref_block.vert",
    "ref_block.frag",
    "hud_text.vert",
    "hud_text.frag",
)
ALLOWED_ACTIONS = {
    "Move",
    "Look",
    "Sprint",
    "Jump",
    "Crouch",
    "PrimaryAction",
    "Aim",
    "Interact",
    "HolsterToggle",
    "Throttle",
    "BrakeReverse",
    "SteerLeft",
    "SteerRight",
    "Handbrake",
    "ExitVehicle",
}
FORBIDDEN_PRESET_TOKENS = ("bgmi", "minecraft", "pubg", "fortnite", "codm", "gta")


def validate_controls_json() -> list[str]:
    errors: list[str] = []
    path = ROOT / "app" / "src" / "main" / "assets" / "input" / "default_controls.json"
    if not path.is_file():
        return [f"Missing controls file: {path.relative_to(ROOT)}"]

    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except json.JSONDecodeError as exc:
        return [f"Invalid JSON in {path.relative_to(ROOT)}: {exc}"]

    if data.get("schema_version") != 1:
        errors.append("default_controls.json schema_version must be 1")

    profile_lower = str(data.get("profile_name", "")).lower()
    for token in FORBIDDEN_PRESET_TOKENS:
        if token in profile_lower:
            errors.append(f"Profile name contains forbidden third-party token: {token}")

    tuning = data.get("tuning", {})
    deadzone = tuning.get("stick_deadzone", -1.0)
    if not (0.0 <= float(deadzone) < 1.0):
        errors.append(f"stick_deadzone out of range [0, 1): {deadzone}")

    layers = data.get("layers", {})
    for required_layer in ("OnFoot", "InVehicle"):
        if required_layer not in layers:
            errors.append(f"Missing control layer: {required_layer}")

    for layer_name, layer_obj in layers.items():
        widgets = layer_obj.get("widgets", [])
        if not isinstance(widgets, list) or not widgets:
            errors.append(f"Layer '{layer_name}' must contain a non-empty widgets list")
            continue
        seen_ids: set[str] = set()
        for w in widgets:
            wid = w.get("id", "")
            if not wid or wid in seen_ids:
                errors.append(f"Duplicate or empty widget id '{wid}' in layer '{layer_name}'")
            seen_ids.add(wid)

            action = w.get("action", "")
            if action not in ALLOWED_ACTIONS:
                errors.append(f"Unknown action '{action}' on widget '{wid}' in '{layer_name}'")

            for coord_key in ("x", "y", "w", "h", "size", "opacity"):
                if coord_key in w:
                    val = float(w[coord_key])
                    if not (0.0 <= val <= 1.0):
                        errors.append(
                            f"Widget '{wid}' field '{coord_key}'={val} outside [0.0, 1.0]"
                        )

    return errors


def validate_shaders() -> list[str]:
    errors: list[str] = []
    shader_dir = ROOT / "shaders"
    for name in REQUIRED_SHADERS:
        if not (shader_dir / name).is_file():
            errors.append(f"Missing required shader: shaders/{name}")
    return errors


def validate_sources() -> list[str]:
    errors: list[str] = []
    for folder in ("engine", "game"):
        base = ROOT / folder
        if not base.is_dir():
            errors.append(f"Missing source directory: {folder}/")
            continue
        for src in sorted(base.rglob("*")):
            if src.suffix not in (".cpp", ".hpp", ".h"):
                continue
            text = src.read_text(encoding="utf-8")
            lines = text.splitlines()
            if len(lines) > MAX_SOURCE_LINES:
                errors.append(
                    f"{src.relative_to(ROOT)} has {len(lines)} lines (limit {MAX_SOURCE_LINES})"
                )
            for idx, line in enumerate(lines, start=1):
                if "TODO" in line or "FIXME" in line:
                    errors.append(f"{src.relative_to(ROOT)}:{idx} contains TODO/FIXME marker")
    return errors


def main() -> int:
    errors: list[str] = []
    errors.extend(validate_controls_json())
    errors.extend(validate_shaders())
    errors.extend(validate_sources())

    if errors:
        for err in errors:
            print(f"ERROR: {err}", file=sys.stderr)
        return 1

    print("Asset, schema, shader, and modular line-limit validation passed.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
