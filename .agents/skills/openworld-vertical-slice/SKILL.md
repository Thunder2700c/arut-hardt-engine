---
name: openworld-vertical-slice
description: Research-first workflow for implementing native Android C++20/Vulkan vertical slices in arut-hardt-engine (dual PBR/Anime NPR shading, Jolt Physics, ozz-animation, and customizable Action-Driven Input System).
---

# Open-World Vertical Slice Skill

Follow this skill for every milestone and feature slice in `arut-hardt-engine`. Always obey [AGENTS.md](../../../AGENTS.md).

## 1. Research-First Verification (Mandatory Before Code)
- Before touching any external library API, Vulkan struct, Gradle/Prefab config, or CMake target, consult live docs (Context7 MCP when active, or official web documentation) and list exact consulted sources in your Implementation Plan.
- Required primary references:
  - Jetpack AGDK `GameActivity 4.4.2` (`game-activity::game-activity_static`, `prefab = true`)
  - Android Vulkan pre-rotation (`currentTransform`, `displaySizeIdentity` swap on 90°/270°, landscape projection aspect, clip-space Z rotation matrix)
  - `VMA v3.5.0`, `EnTT v3.16.0`, `Jolt Physics v5.7.0`, `ozz-animation v0.17.0`, `fastgltf`, `stb_image`, `miniaudio v0.11.26`
- Verify actual repository files before editing. Never rely on stale memory.

## 2. Modular Architecture & File Size Cap
- Keep every source file clean and cohesive (hard cap ~400–450 lines/file).
- Strict subsystem ownership:
  - `engine/platform/` — `GameActivity` glue, lifecycle, `input_router`, `control_scheme`, `hud_customizer`, `logger`
  - `engine/renderer/` — `vk_context`, `vk_swapchain`, `vk_allocator`, `vk_pipeline_pbr`, `vk_pipeline_anime`, `vk_shadows`, `vk_renderer`
  - `engine/physics/` — `jolt_world`, `character_body`, `active_ragdoll`, `vehicle_controller`
  - `engine/animation/` — `ozz_runtime`, `ik_solver`, `socket_attachments`
  - `engine/audio/` — `audio_engine`
  - `game/` — `city_scene`, `actor_system`, `npc_ai`, `mission_system`
  - `tools/` — `build_shaders.py`, `validate_assets.py`

## 3. Dual-Shading Harmony (World PBR + Anime NPR)
- **World PBR (`vk_pipeline_pbr`):** Realistic asphalt, curbs, sidewalks, buildings, glass facades, PBR maps (albedo/normal/metallic-roughness), HDR sky/IBL, ACES tone mapping, texel-snapped cascaded directional shadows.
- **Anime NPR (`vk_pipeline_anime`):** Dedicated 2–3 band stepped cel shading tinted by the scene's actual directional sun + HDR irradiance so characters integrate naturally into the realistic city, clean face normals, crisp rim lighting, optional distance-faded outlines.
- **Vulkan Mobile Discipline:** Tile-based GPU friendly render passes (proper `loadOp`/`storeOp`, transient depth where possible), locked `sensorLandscape` + verified `preTransform`, log `SWAPCHAIN extent=WxH currentTransform=X preTransform=Y aspect=Z`.

## 4. Physics, Animation & Zero Fake Fallbacks
- **Jolt Physics (`v5.7.0`):** Keep `JPH_USE_VK=OFF` initially. `CharacterVirtual` is the single authoritative world transform.
- **`ozz-animation` (`v0.17.0`):** Load real authored `.glb` clips via `fastgltf`. Use root-motion extraction / planar stripping so loops never drift or snap back. Use `IKTwoBoneJob` (feet + hand reach) and `IKAimJob` (head/aim).
- **Zero Fake Procedural Animation:** Never write sin/cos walk/kick/jump fallbacks or cube/tube stick-man characters. Missing models/clips must log an explicit error and hold bind pose.
- **Sockets & Physical Realism:** Track props attached via skeleton socket matrices: `hand_r`, `back_spine_primary`, `back_spine_secondary`, `hip_l`, `hip_r`.
- **Debug HUD Badges:** Always display live `SCENE: <name>`, `ANIM: <source/clip>`, and `FPS: <val>`.

## 5. Original Action-Driven Input System
- Never hardcode pixel coordinates and never name presets after third-party games.
- Load normalized (`0.0–1.0`) widget configs from `app/src/main/assets/input/default_controls.json`.
- Route touch and USB-C/Bluetooth gamepad inputs into one abstract Action Bus (`Move`, `Look`, `Sprint`, `Jump`, `Crouch`, `PrimaryAction`, `Aim`, `Interact`, `HolsterToggle`, `Throttle`, `BrakeReverse`, `SteerLeft`, `SteerRight`, `Handbrake`, `ExitVehicle`).
- Camera touch-look invariants: atomic `exchange(0.0f)` consumption once per frame; dedicated camera pointer ID; accumulate ONLY on `ACTION_MOVE`; zero deltas on `ACTION_DOWN`, `ACTION_UP`, `ACTION_POINTER_UP`, `ACTION_CANCEL`, and pause/resume.
- Support context layers (`OnFoot`, `CombatAim`, `InVehicle`), proximity-gated `context_pill` prompts, and live HUD customization (drag/resize/opacity/sensitivity/save/reset). Auto-hide touch overlays when gamepad input is active.

## 6. Verification & Honest Reporting
- Never leave `// TODO` stubs in files claimed complete.
- Never run heavy native C++ / Gradle / APK compiles locally on the Android/Termux host; run Python validators and lightweight checks locally, and compile ARM64 APKs via GitHub Actions.
- Export runtime logs to `Downloads/OpenWorldEngine/runtime.log` on pause/shutdown.
- Always distinguish:
  1. **Source Written** (files edited/created + local validator checks)
  2. **CI Compiled** (GitHub Actions ARM64 APK workflow result)
  3. **S23 FE Device Verified** (tested on physical Exynos 2200 / Xclipse 920 device)
