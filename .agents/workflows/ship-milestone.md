---
description: Execute and ship one milestone slice for arut-hardt-engine following research-first, modular C++20, and CI-verified standards.
---

# `/ship-milestone` Workflow

Run these steps strictly in order for each milestone (never skip ahead to the next milestone before the current one builds green in GitHub Actions and is verified on the Samsung Galaxy S23 FE 5G):

1. **Read Rules & Ground Truth**
   - Read `AGENTS.md` and `.agents/skills/openworld-vertical-slice/SKILL.md`.
   - Inspect only the relevant directories/files for the current milestone (do not rely on stale memory).
   - Confirm the previous milestone gate is complete and device-verified (except M0).

2. **Live Documentation Check**
   - Query live documentation (Context7 MCP when connected, or official web docs) for every API, CMake target, Vulkan struct, or Gradle/Prefab config touched in this milestone.
   - Confirm third-party licensing compatibility (`MIT` / `Apache-2.0` / `BSD` / `MIT-0` / `CC0`) and plan updates to `THIRD_PARTY_LICENSES.md`.

3. **5-Bullet Implementation Plan (Wait for Approval When Needed)**
   Output a concise 5-bullet plan covering:
   - Milestone objective & exact exit criteria on S23 FE.
   - Exact files to create/modify (each kept under ~400–450 lines).
   - Exact live docs/APIs/versions verified.
   - Key anti-bug invariants enforced (preTransform, camera spin lock, root motion, zero procedural animation, action-bus input).
   - Verification path (local Python validators + GitHub Actions ARM64 APK workflow + on-device runtime log checks).

4. **Implement Complete Modular Code**
   - Write full, compiling, stub-free code (no `// TODO` placeholders in completed files).
   - Keep file sizes strictly under ~400–450 lines; split subsystems cleanly rather than growing god-files.
   - Preserve MPL-2.0 licensing hygiene for core engine source files.
   - Update `THIRD_PARTY_LICENSES.md` whenever adding a third-party dependency.

5. **Lightweight Local Checks (No Heavy Native Builds on Device)**
   - Run Python validators (`tools/validate_assets.py`, `python3 -m json.tool` for JSON schemas, syntax checks on `tools/*.py`, YAML sanity checks on `.github/workflows/*.yml`).
   - Run line-count checks on modified C++/header files to ensure the ~450-line limit is respected.
   - Check `git status` and `git diff --stat`.

6. **Report & CI Handoff Checklist**
   - Commit completed changes cleanly with a descriptive message (and push to GitHub when authorized so GitHub Actions builds the ARM64 APK).
   - Report clearly under three separate headings:
     - **Source Written** (exact created/modified files + local validator results)
     - **CI Compiled** (exact workflow run status or pending instructions)
     - **S23 FE Device Verified** (exact test steps & expected `Downloads/OpenWorldEngine/runtime.log` lines, e.g., `SWAPCHAIN extent=WxH currentTransform=X preTransform=Y aspect=Z`, GPU name, FPS, scene/anim badges)
