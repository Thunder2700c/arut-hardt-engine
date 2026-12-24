# AGENTS.md — Master Rules for `arut-hardt-engine`

> Always-on project rules for every coding agent session. Read this file first before planning or modifying any code.

## 1. Project Identity, Vision & Licensing
- **Platform:** Native Android ONLY (`arm64-v8a`, Android API 26+, strictly `sensorLandscape`).
- **Primary Target Hardware:** Samsung Galaxy S23 FE 5G (Exynos 2200, AMD Xclipse 920 GPU, 8 GB RAM, 128 GB storage). Maintain 30–60 FPS thermal stability.
- **Workflow:** Side-by-side engine + playable open-world game development (Rockstar RAGE + GTA model), starting from a clean empty repository.
- **Visual Direction (Dual-Shading Harmony):**
  - **World (Unreal-Style Realistic PBR):** Modern urban city with asphalt roads, curbs, sidewalks, buildings, glass facades, streetlights, PBR textures (albedo, normal, metallic-roughness), HDR sky/IBL cubemaps, ACES tone mapping, and texel-snapped cascaded directional shadows.
  - **Characters (Anime NPR — Genshin Impact / Ananta / Neverness to Everness look):** Dedicated NPR cel-shading pipeline (2–3 stepped light bands tinted by the scene's directional sun + HDR irradiance), clean face normal handling, crisp rim lighting, and optional distance-faded outlines.
- **Gameplay Direction (GTA-Style Physical Realism):**
  - Realistic human body, per-limb hitboxes, localized damage multipliers (head/torso/arms/legs), active Euphoria-style powered ragdolls (staggers, bumps, momentum-preserving falls, get-up recovery).
  - Physical interaction: arm/hand IK reaching to pick up items, equipping to `hand_r` socket, and visibly holstering unequipped gear onto `back_spine_primary`, `back_spine_secondary`, `hip_l`, and `hip_r`.
  - Drivable vehicles with realistic suspension/steering/transmission and seamless enter/exit transitions.
  - Reactive NPC actors sharing the exact same body, limb damage, and ragdoll architecture as the player.
  - 100% custom data-driven JSON missions and 100% custom music/songs + spatial SFX.
- **Open-Source Protection (Anti-Lock-In / Anti-Royalty):**
  - Core engine source files target **MPL-2.0** (`LICENSE`).
  - Third-party libraries must be permissive (`MIT`, `Apache-2.0`, `BSD`, `MIT-0`, or `CC0`) with original notices recorded in `THIRD_PARTY_LICENSES.md`.
  - **Clean-Room Rule:** Never copy proprietary Unity, Unreal, Godot, or Rockstar code, Blueprints, shaders, UI presets, or restricted assets.

## 2. Hybrid Multi-Language Architecture (Strict Boundaries)
Do NOT embed heavy desktop runtimes (like .NET/Mono) inside the Android APK.

### Inside Android ARM64 Runtime (Native C++20 ONLY)
- **Android Shell:** Jetpack AGDK **`androidx.games:games-activity:4.4.2`** (`GameActivity`, Prefab static target `game-activity::game-activity_static`) — NEVER legacy `NativeActivity`.
- **Graphics:** **Vulkan 1.1+** + **VulkanMemoryAllocator (`VMA v3.5.0`, MIT)** via CMake.
- **ECS:** **EnTT (`v3.16.0`, MIT)**.
- **Physics, Ragdolls & Vehicles:** **Jolt Physics (`v5.7.0`, MIT)** — `CharacterVirtual`, `Ragdoll` + `Ragdoll::DriveToPoseUsingMotors`, per-limb hitboxes with body-part user data, `VehicleConstraint`. Keep `JPH_USE_VK=OFF` initially for mobile stability.
- **Skeletal Animation & IK:** **`ozz-animation` (`v0.17.0`, MIT)** — SIMD sampling, crossfading, `IKTwoBoneJob` (feet + hand reach), `IKAimJob` (head look-at / aiming), `MotionExtraction` / `MotionBlendingJob`.
- **Asset Loading:** **`fastgltf`** (MIT) for `.glb` models/skins/animations + **`stb_image`** (MIT/Public Domain) for PNG/JPG/TGA/HDR textures (KTX2/BasisU later).
- **Audio:** **`miniaudio` (`v0.11.26`, MIT-0)** for streaming `.mp3`/`.wav`/`.flac`/`.ogg` music and 3D spatial SFX.

### Offline Tooling & Data (Outside the APK)
- **Python 3 (`tools/`):** `tools/build_shaders.py` (GLSL -> SPIR-V), `tools/validate_assets.py`, JSON schema validation for input layouts and missions.
- **Rust (`tools/`, optional later):** Add only when profiling justifies faster offline open-world chunk/asset packing.
- **Data-Driven Gameplay (`app/src/main/assets/`):** JSON files for control profiles (`input/default_controls.json`), mission graphs/triggers, vehicle tuning, and weapon/item sockets.

### Build & Quota Strategy
- Edit code, run Python validators, and run lightweight host checks locally (never run heavy native C++/Gradle/APK builds on the phone).
- Offload ALL full Android ARM64 APK compiles to **GitHub Actions** (`.github/workflows/android-apk.yml`).

## 3. Research-First Engineering Protocol (Zero Hallucination)
Never guess library APIs, Vulkan structs, or CMake targets from memory. Before implementing ANY subsystem, query live documentation (Context7 MCP when connected, or official web docs) and cite the exact docs consulted in your Implementation Plan:
- Context7 MCP: `https://context7.com/get-started.md`
- Jetpack AGDK `GameActivity`: `https://developer.android.com/games/agdk/game-activity`
- Android Vulkan & Pre-Rotation: `https://docs.vulkan.org/tutorial/latest/14_Android.html` & `https://developer.android.com/games/optimize/vulkan-prerotation`
- Mobile Vulkan Best Practices: `https://github.com/KhronosGroup/Vulkan-Samples`
- VMA (`v3.5.0`): `https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator`
- Jolt Physics (`v5.7.0`): `https://github.com/jrouwe/JoltPhysics`
- `ozz-animation` (`v0.17.0`): `https://github.com/guillaumeblanc/ozz-animation`
- `EnTT` (`v3.16.0`): `https://github.com/skypjack/entt`
- `fastgltf`: `https://github.com/spnda/fastgltf`
- `miniaudio` (`v0.11.26`): `https://github.com/mackron/miniaudio`

## 4. Non-Negotiable Anti-Bug & Anti-Spaghetti Laws
1. **Small Modular Files (~400–450 Lines/File Hard Limit):** Never create monolithic god-files.
   - `engine/platform/`: `android_app.cpp`, `input_router.cpp`, `control_scheme.cpp`, `hud_customizer.cpp`, `logger.cpp`
   - `engine/renderer/`: `vk_context.cpp`, `vk_swapchain.cpp`, `vk_allocator.cpp`, `vk_pipeline_pbr.cpp`, `vk_pipeline_anime.cpp`, `vk_shadows.cpp`, `vk_renderer.cpp`
   - `engine/physics/`: `jolt_world.cpp`, `character_body.cpp`, `active_ragdoll.cpp`, `vehicle_controller.cpp`
   - `engine/animation/`: `ozz_runtime.cpp`, `ik_solver.cpp`, `socket_attachments.cpp`
   - `engine/audio/`: `audio_engine.cpp`
   - `game/`: `city_scene.cpp`, `actor_system.cpp`, `npc_ai.cpp`, `mission_system.cpp`
   - `tools/`: `build_shaders.py`, `validate_assets.py`
2. **Landscape + Vulkan `preTransform` Correct From Commit 1:**
   - Lock `AndroidManifest.xml` to `android:screenOrientation="sensorLandscape"`.
   - In `vk_swapchain.cpp`, set `preTransform = capabilities.currentTransform`. When `currentTransform` is `ROTATE_90` or `ROTATE_270`, swap `currentExtent.width/height` to compute `displaySizeIdentity` for `imageExtent` while keeping the logical landscape aspect ratio (`logicalW / logicalH`) and multiplying clip-space projection by the matching Z pre-rotation matrix (`preRotate * projection * view * model`).
   - Log `SWAPCHAIN extent=WxH currentTransform=X preTransform=Y aspect=Z` on every startup/recreate.
3. **Zero Infinite Camera Spin Bug:**
   - Never add auto-orbit or turntable yaw increments in gameplay mode.
   - Consume touch-look deltas (`look_dx`, `look_dy`) atomically via `exchange(0.0f)` once per frame.
   - Accumulate ONLY on `ACTION_MOVE` for a dedicated camera pointer ID; reset to `0.0f` on `ACTION_DOWN`, `ACTION_UP`, `ACTION_POINTER_UP`, `ACTION_CANCEL`, and pause/resume.
4. **Zero Teleporting / Snap-Back Root Motion Bug:**
   - Jolt `CharacterVirtual` is the single authoritative world transform. Use `ozz-animation` root-motion extraction / planar stripping so skeletal clips never drift from the capsule and snap back on loop.
5. **Zero Fake Procedural Animation / Cube-Stick-Man Garbage:**
   - Never write sin/cos procedural human walk/kick/jump fallbacks or primitive tube/cube characters.
   - All human animations come from authored `.glb` clips loaded into `ozz-animation`. If a model or clip is missing, log an explicit error and hold bind pose.
   - Always render live diagnostic badges on the debug HUD: `SCENE: <name>`, `ANIM: <source/clip>`, `FPS: <val>`.
6. **100% Original, Refined Custom Mobile Control System (No Copied Game Presets):**
   - Never hardcode pixel coordinates and never name presets after third-party games.
   - Action-driven input bus: `Move`, `Look`, `Sprint`, `Jump`, `Crouch`, `PrimaryAction`, `Aim`, `Interact`, `HolsterToggle`, `Throttle`, `BrakeReverse`, `SteerLeft`, `SteerRight`, `Handbrake`, `ExitVehicle`.
   - AAA touch ergonomics: floating/fixed left thumbstick with inner dead-zone, radial sprint-lock push zone, multi-touch pointer-ID isolation, smooth camera sensitivity/acceleration curves, subtle press feedback, safe-area inset margins.
   - Context-aware HUD layers (`OnFoot`, `CombatAim`, `InVehicle`) with proximity-gated contextual prompts (`visible_only_near_target`).
   - Defaults loaded from `app/src/main/assets/input/default_controls.json` (normalized `0.0–1.0` coordinates); live drag/resize/opacity/sensitivity HUD customizer with save/reset user profiles.
   - Physical USB-C/Bluetooth gamepad parity routed into the same Action Bus, auto-hiding touch overlays when gamepad input is active.
7. **Complete Code Only & Honest Verification:**
   - Zero `// TODO` stubs or skipped implementations in files claimed complete.
   - Always report **Source Written**, **CI Compiled**, and **S23 FE Device Verified** separately.
   - Export runtime logs (GPU name, Vulkan version, FPS, frame times, active scene/anim, thermal zone) to `Downloads/OpenWorldEngine/runtime.log` on pause/shutdown.

## 5. Sequential Milestone Roadmap
Build strictly ONE milestone at a time. Never start the next milestone until the current milestone builds green in GitHub Actions and is verified on the S23 FE:
- **M0 — Bulletproof Native Foundation:** Harness files, `LICENSE` (MPL-2.0), modular directories, `GameActivity 4.4.2` + landscape Vulkan 1.1 + `VMA v3.5.0` + verified `preTransform` + `tools/build_shaders.py` + GitHub Actions ARM64 APK workflow rendering an upright, unstretched 3D perspective test grid, HDR sky gradient, and one lit 3D reference block with diagnostics.
- **M1 — Dual Shading (Unreal PBR City Block + Anime NPR Shader) & Custom Action Input System:** `fastgltf` + `stb_image`, World PBR (asphalt, sidewalks, multi-story buildings, cascaded shadows, ACES), Anime NPR shader (scene-tinted stepped cel + rim light + clean face normals), Action-Driven Touch + Gamepad router (`default_controls.json`, floating stick + sprint-lock, smooth multi-touch look, live HUD customizer).
- **M2 — Real Rigged Anime Character, Jolt Body & Custom Music:** Jolt `v5.7.0` (`CharacterVirtual`), `ozz-animation v0.17.0` playing real `.glb` mocap clips with crossfades + collision-swept 3P camera, `miniaudio v0.11.26` streaming custom soundtrack + footsteps.
- **M3 — GTA Physical Realism:** Per-limb Jolt hitboxes + localized damage, `Ragdoll::DriveToPoseUsingMotors` hit staggers/falls/get-up recovery, `IKTwoBoneJob` foot placement + hand reach, contextual pickups, visible back/hip sockets (`hand_r`, `back_spine_primary`, `back_spine_secondary`, `hip_l`, `hip_r`).
- **M4 — Drivable Vehicle & Reactive NPCs:** Jolt `VehicleConstraint` car (suspension/steering/wheel rotation/enter-exit, auto `OnFoot` <-> `InVehicle` layer switch), 5–10 reactive NPCs sharing the same physical actor/damage/ragdoll system.
- **M5 — Custom Mission System & Open-World Chunk Streaming:** JSON-driven missions/objectives/triggers/cutscene beats + async distance-based city chunk streaming within 8 GB RAM.
