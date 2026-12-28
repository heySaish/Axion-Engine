# Axion Engine

An independent, reusable, mobile-first native 3D game engine in modern C++
(20), targeting Android first. First consumer: *Oxide Horizon* (separate
repository — no gameplay lives here).

**Status: Milestone 1 complete; driving-slice S1 in progress.** Modular
engine foundation (core/math/input/assets/scene/renderer/platform) plus a
GameActivity app on OpenGL ES 3.0 — now rendering a procedural terrain
test scene through the public renderer facade (camera + mesh submission,
context-loss-safe GPU resources). See `ARCHITECTURE.md` for what exists,
what does not, and `ROADMAP.md` for milestone gates.

## Build (native-first)

CMake owns the C++ build; the NDK compiles native libraries; Gradle only
packages the APK. Full instructions, pinned versions, Colab CLI procedure,
and the manual device checklist: [`docs/BUILDING.md`](docs/BUILDING.md).

```bash
scripts/build_host.sh        # host unit tests, no Android SDK needed
scripts/install_android_sdk.sh   # one-time pinned SDK/NDK install
scripts/build_android.sh     # CMake/NDK native build, then Gradle packaging
# -> android/app/build/outputs/apk/debug/app-debug.apk
```

No machine-specific paths are committed: SDK/NDK come from
`ANDROID_SDK_ROOT`/`ANDROID_NDK_ROOT` env vars (gitignored
`android/local.properties` is only an optional fallback).

## Layout

```
engine/    core math input assets scene renderer platform (axion::* targets)
apps/      android-prototype (thin android_main adapter)
android/   Gradle packaging project (never compiles C++; see BUILDING.md)
tests/     dependency-free host unit tests (CTest)
docs/      BUILDING.md
cmake/     pinned dependency fetching (GLM, GameActivity native sources)
scripts/   build_host.sh / build_android_native.sh / build_android.sh / install_android_sdk.sh
```

## Docs

- [`ARCHITECTURE.md`](ARCHITECTURE.md) — modules, ownership/lifecycle, build ownership
- [`ROADMAP.md`](ROADMAP.md) — milestones and exit gates
- [`docs/BUILDING.md`](docs/BUILDING.md) — builds, Colab CLI, CI, device checklist
- [`THIRD_PARTY.md`](THIRD_PARTY.md) — pinned dependencies and licenses

## License

Apache-2.0 — see [`LICENSE`](LICENSE). Third-party attributions in
[`THIRD_PARTY.md`](THIRD_PARTY.md).
