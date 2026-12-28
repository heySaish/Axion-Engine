# Axion Engine — Architecture

Status: Milestone 1 (Android rendering prototype). This document describes what
exists today, not aspirations. Anything marked *foundation* is deliberately narrow;
anything not built is listed under Limitations.

## Vision and constraints

Axion is an independent, reusable, mobile-first native 3D game engine in C++20.
First target: Android. First consumer: *Oxide Horizon* (a separate repository —
no gameplay lives here). Baseline graphics: OpenGL ES 3.0. No Vulkan yet.
No large third-party engine dependency. JNI only where Android requires it
(currently: none in first-party code; GameActivity handles the Java bridge).

## Module map

```
apps/android-prototype/   android_main entry point, prototype configuration only
android/                  Gradle project (APK packaging, pins, manifest, Activity)
engine/
  core/       Logging, assertions, time/frame timing, arena allocator
  math/       GLM type aliases + Transform (column-major, matches GLSL/OpenGL)
  input/      Platform-independent touch/key/gamepad state (no Android types)
  assets/     IFileSystem interface, std::filesystem impl, cached byte/text loads
  scene/      Owning Scene, Entity ids, parent/child transform hierarchy
  renderer/   Public facade Renderer + Camera + MeshData (portable); the
              OpenGL ES 3.0 / EGL backend (opengl::OpenGlRenderer) is internal
  platform/   Android/GameActivity host: lifecycle, surface, input translation,
              AAssetManager-backed file system, logcat sink, game callbacks
              (HostContext/HostHooks) (Android only)
tests/        Dependency-free test harness + tests for all portable modules
```

### Dependency rules

| Module    | May depend on                     | Must not depend on        |
|-----------|-----------------------------------|---------------------------|
| core      | stdlib                            | anything Axion, Android   |
| math      | GLM (pinned, see THIRD_PARTY.md)  | platform, renderer        |
| input     | core, math                        | Android headers           |
| assets    | core                              | Android headers           |
| scene     | core, math                        | renderer, platform        |
| renderer  | core, math; EGL/GLES on Android (internal backend only) | GameActivity, scene |
| platform  | core, input, assets, renderer     | gameplay, scene (S1)      |
| prototype | platform, renderer                | engine internals          |

`core` never links Android libs: on Android the platform module installs a
logcat sink into core's portable sink interface.

## Ownership and lifecycle

- **Android app thread.** GameActivity's `android_native_app_glue` runs
  `android_main` on its own thread. All engine/platform/renderer objects are
  created, used and destroyed on that thread. The Java main thread only
  forwards lifecycle commands. No locking is therefore needed in M1; do not
  call engine APIs from Java/JNI threads without revisiting this.
- **Surface / EGL.** `APP_CMD_INIT_WINDOW` → renderer creates EGL display,
  config, ES3 context and window surface, makes it current, uploads GPU
  resources. `APP_CMD_TERM_WINDOW` → renderer releases GPU resources
  (mesh, shader) *before* destroying the surface/context, while still
  current. `APP_CMD_DESTROY` / loop exit → `Shutdown()` again (idempotent).
  `APP_CMD_WINDOW_RESIZED` → renderer stores new size; viewport is applied
  on the next frame while the context is current.
- **Pause/resume.** `APP_CMD_PAUSE`/`STOP` stop drawing and the looper blocks
  (no busy-wait). `APP_CMD_RESUME`/`START` re-enable drawing only when a
  window exists. `destroyRequested` exits the loop after cleanup.
- **GPU resources are RAII and move-only** (`GlContext`, `ShaderProgram`,
  `Mesh`): destructors release handles, but explicit `Release()`/`Shutdown()`
  while the context is current is the required path; destructors assume the
  same precondition and log rather than risk GL calls without a context.
- **Scene** owns entities (`unique_ptr`). Parents/children are non-owning
  pointers valid only while both live in the same `Scene`.
- **Assets.** `AssetManager` borrows an `IFileSystem` (non-owning) and owns
  its cache. Cached pointers stay valid until the manager is destroyed or
  the entry is reloaded; `std::unordered_map` node storage is not moved by
  rehash, and callers must not retain pointers across manager destruction.
- **Arena** owns one buffer, frees it in its destructor, never moves blocks
  on `Reset()` (memory is reused; previously handed pointers are invalidated
  by contract, not by the allocator).

## Rendering

Game code uses the stable facade in `axion/renderer/Renderer.h` —
`BeginFrame(camera) → Submit(meshHandle, worldMatrix)* → EndFrame() →
SwapBuffers()` — plus portable `Camera` and `MeshData` value types. No
OpenGL/EGL types appear in the facade header; `opengl::OpenGlRenderer` is
the internal Android backend (persistent ES3 context, one built-in lit
vertex-color material with cached uniform locations, depth testing).

**Resource lifetime / context loss:** `CreateMesh` moves CPU `MeshData`
into the facade registry (generational `MeshHandle`s; stale handles are
rejected loudly). GPU buffers are uploaded while a context is initialized
and released by `Shutdown()` on surface termination; CPU data is retained
and re-uploaded by the next `Initialize`, so games survive Android surface
recreation without recreating meshes. `DestroyMesh` releases CPU+GPU data
and invalidates outstanding handle copies via generation bump.

The S1 test scene (`apps/android-prototype`) submits one procedural
terrain mesh explicitly from its render hook — there is no host auto-draw
and no `Scene` integration yet. Frame loop performs no heap allocation in
engine code (logging buffers are stack arrays; the mesh registry only
mutates on create/destroy/init). Errors are logged with the GL/EGL error
code; drawing after a failed init logs once and returns `false` instead of
silently continuing.

## Error handling policy

No silent failures. Constructors that can fail return `bool` plus an
out-error string (assets) or log via `AXION_LOG_*` (platform/renderer/core).
`AXION_ASSERT` is active outside `NDEBUG`; `AXION_VERIFY` always evaluates
and aborts with a log message on failure. Allocation failure in the arena
returns `nullptr` and logs — callers must check. Host (non-Android) builds
exclude EGL/GLES code; portable renderer methods report "unsupported on this
platform" and return `false` rather than faking a context.

## Dependency evaluation (summary)

- **GLM 1.0.3** (commit `8d1fd52e…`): adopted. Header-only, MIT, column-major
  (matches OpenGL/GLSL), mature. Axion exposes its own aliases/`Transform`
  so call sites do not scatter `glm::` or depend on GLM headers beyond the
  math module's public headers. See `THIRD_PARTY.md`.
- **GameActivity 2.0.2** (`androidx.games:games-activity`): adopted over
  `NativeActivity` (deprecated path, blocks UI/indexed input fixes). Its
  bundled `android_native_app_glue` is used — *not* the NDK copy — per
  Google docs. CMake downloads the pinned, hash-verified AAR and compiles
  its native sources directly (`cmake/AxionGameActivity.cmake`); Gradle
  consumes the same AAR version for Java packaging only. The Prefab static
  lib is deliberately not used: it only becomes a CMake package after AGP
  runs, which would invert the build ownership below.
- **No test framework dependency:** a ~150-line harness in `tests/` keeps the
  build reproducible offline apart from pinned GLM/GameActivity fetches.
- Rejected for M1: Vulkan (explicit non-goal), a big engine/feature libs,
  Gradle plugins beyond AGP, C++23 (NDK/toolchain baseline is C++20).

## Limitations (honest)

- Android-only rendering; no desktop window/GL backend yet.
- S1 terrain-only test scene (procedural heightfield + orbit camera);
  no vehicle, no textures, no scene rendering (explicit mesh submit
  only), no asset decoding beyond bytes/text.
- Touch drag rotates the prototype; keyboard mapping is partial (BACK/ESC
  and a few keys), gamepad state exists in `axion::input` but no Android
  gamepad translation is wired yet.
- Scene transform updates are per-scene-root recursion; no dirty-subtree
  culling beyond the dirty flag set on local-transform/parent changes.
- No automated on-device/emulator render test in CI; CI builds the APK and
  runs host unit tests. On-device launch is a manual checklist item
  (`docs/BUILDING.md`).

## Build ownership (native-first)

- **CMake owns the C++ engine build**: targets, C++20, GLM fetch,
  GameActivity native sources, EGL/GLES linkage, and the
  `build/android/package/<ABI>/libaxion_prototype.so` output contract.
- **The NDK compiles native libraries** via `android.toolchain.cmake`
  (`scripts/build_android_native.sh`, standalone CMake configure).
- **Gradle only packages the Android application**: manifest, resources,
  Java GameActivity class, and the prebuilt `.so`. It has no
  `externalNativeBuild`, no Prefab, and no NDK/CMake versions; a
  `preBuild` check fails packaging if the CMake `.so` is missing instead
  of silently shipping a library-less APK.
- **No machine paths in the repo.** SDK/NDK locations come from
  `ANDROID_SDK_ROOT`/`ANDROID_HOME`/`ANDROID_NDK_ROOT` env vars, with
  `android/local.properties` (`sdk.dir`) as a gitignored, machine-local
  fallback. `local.properties` must never be committed (see `.gitignore`).

## Extending

New renderer backends (e.g. Vulkan) must sit behind `axion::renderer`
config/stats concepts without leaking backend types into `scene`/`input`.
New platforms implement `IFileSystem` and input translation in `platform/`,
never in portable modules. See `ROADMAP.md`.
