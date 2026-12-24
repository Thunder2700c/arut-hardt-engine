# Third-Party Licenses

All third-party dependencies used by `arut-hardt-engine` must use permissive open-source licenses (`MIT`, `Apache-2.0`, `BSD`, `MIT-0`, or `CC0`). Original license notices are preserved below.

## M0 Dependencies

### VulkanMemoryAllocator (VMA) `v3.5.0`
- **Repository:** https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator
- **License:** MIT
- **Usage:** GPU memory allocation inside `engine/renderer/vk_allocator.cpp`.
- **Integration:** CMake `FetchContent` pinned to tag `v3.5.0`.

### Jetpack AGDK `androidx.games:games-activity:4.4.2`
- **Source:** Google Maven (`androidx.games:games-activity:4.4.2`)
- **License:** Apache-2.0
- **Usage:** Native Android `GameActivity` shell and Prefab static glue (`game-activity::game-activity_static`).

### AndroidX AppCompat `androidx.appcompat:appcompat:1.7.0`
- **Source:** Google Maven (`androidx.appcompat:appcompat:1.7.0`)
- **License:** Apache-2.0
- **Usage:** Required `Theme.AppCompat.NoActionBar` theme base for `GameActivity`.

## Planned Milestones (Not Yet Integrated in M0)
- `EnTT v3.16.0` (MIT) — M1/M2
- `fastgltf` (MIT) + `stb_image` (MIT / Public Domain) — M1
- `Jolt Physics v5.7.0` (MIT, `JPH_USE_VK=OFF`) — M2
- `ozz-animation v0.17.0` (MIT) — M2
- `miniaudio v0.11.26` (MIT-0) — M2
