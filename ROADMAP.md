# Axion Engine — Roadmap

Milestone gates are exit criteria, not dates. Do not start a milestone's
scope creep before the previous gate is verified on a real build.

## M1 — Android rendering prototype (this milestone)

- [x] Modular CMake engine skeleton: core, math, input, assets, scene,
      renderer, platform (portable parts host-testable).
- [x] GameActivity Android app (arm64-v8a, minSdk 26, target/compileSdk 34).
- [x] OpenGL ES 3.0 EGL context, configurable clear color, one shader/mesh
      draw, surface init/resize/term, pause/resume, clean GPU teardown.
- [x] Touch input translation into `axion::input`; asset probe via
      AAssetManager; logcat logging.
- [x] Host unit tests (core/math/input/assets/scene/renderer config).
- [x] GitHub Actions: host tests + debug APK artifact.
- [ ] **Gate:** install the CI/local debug APK on a physical arm64 device
      (or emulator with GLES3), confirm launch rendering, backgrounding/
      resume, rotation/resize, and logcat init lines; record device/Android
      version in the PR/release notes. *Not done by CI — manual step.*

## Driving slice — S1 terrain prerequisites (current)

Game-driven sequence (supersedes generic-SDK-first ordering; see chat
assessment approved by maintainer):

- [x] Camera value type (host-tested matrices), `MeshData` CPU source
      data with validation, renderer facade (`BeginFrame/Submit/EndFrame`)
      over an internal OpenGL backend, context-loss re-upload from
      retained CPU mesh data, touch enumeration in `axion::input`.
- [x] Procedural terrain (single deterministic height function shared by
      mesh generation and sampling) + orbit camera test scene.
- [x] Local gates G0–G4: host tests, NDK build, JNI symbol, 16 KB
      alignment, packaged-APK verification.
- [ ] **Gate G5:** device run of the terrain scene (orbit drag,
      background/resume across surface recreation, resize, clean logcat).
      *Pending maintainer device test — do not start vehicle (S2) yet.*

## M2 — Renderer foundations

Shader/mesh/texture resource types with explicit lifetimes independent of a
single triangle; uniform-location caching; render stats retained; config
from a real asset file instead of code constants; camera type in `scene` or
`math`; resize-driven projection test on device. Exit: textured quad +
camera move driven by touch/keyboard, still zero per-frame heap allocation.

## M3 — Scene and assets usable by a game

Entity components minimalism decided by Oxide Horizon's needs (no ECS
framework until a consumer proves the shape); model loading behind
`axion::assets` (format chosen then, with license review); Android gamepad
translation; deterministic host tests for every new portable type.

## M4 — First consumer vertical slice (in Oxide Horizon repo)

Axion stays engine-only; the driving game consumes versioned Axion builds.
Vulkan evaluation only after the GLES3 renderer has a real scene to compare
against, with frame-time measurements on target devices.

## Non-goals until explicitly revisited

Gameplay, physics, audio, networking, editor tooling, iOS/desktop ports,
Vulkan, a replacement for GLM, and any abstraction with a single caller and
no test.

## Known risks

- GameActivity/AGP/NDK version coupling: upgrades are one pinned change at a
  time (see `docs/BUILDING.md` version table), never bundled upgrades.
- GPU driver variance (ES3 config fallbacks, context loss on backgrounding):
  context-loss handling is *not* in M1 beyond surface term/re-init; M2 must
  decide the policy before larger GPU state exists.
