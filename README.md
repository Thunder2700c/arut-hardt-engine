# arut-hardt-engine

Native Android-only (`arm64-v8a`, API 26+, `sensorLandscape`) C++20 / Vulkan 1.1 open-world 3D game engine and playable game developed side by side (target hardware: Samsung Galaxy S23 FE 5G — Exynos 2200 / AMD Xclipse 920).

## License
- **Core engine source:** Mozilla Public License 2.0 ([LICENSE](LICENSE))
- **Third-party libraries:** Permissive only ([THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md))

## Current Milestone: M0 — Bulletproof Native Foundation
- Jetpack AGDK `GameActivity 4.4.2` (`game-activity::game-activity_static` via Prefab)
- Vulkan 1.1 + `VMA v3.5.0`
- Verified Android `preTransform` + `displaySizeIdentity` swap + landscape projection aspect + Z pre-rotation matrix
- Coastal golden-hour HDR sky gradient (ACES tone mapped), perspective ground grid, lit 3D reference monolith, crisp pre-rotated diagnostic HUD (`SCENE`, `ANIM`, `FPS`, GPU)
- Action-driven input router loading `app/src/main/assets/input/default_controls.json` with atomic touch-look deltas
- Runtime log export to `Downloads/OpenWorldEngine/runtime.log` on pause/shutdown

## Build (CI Offload)
Full ARM64 APK builds run via `.github/workflows/android-apk.yml`. Locally, run:
```bash
python3 tools/validate_assets.py
python3 tools/build_shaders.py --check
```
