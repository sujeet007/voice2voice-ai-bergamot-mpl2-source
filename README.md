# Voice2Voice AI — Bergamot MPL-2.0 Corresponding Source

This repository provides the exact **Mozilla Public License Version 2.0 (MPL-2.0)** Corresponding Source for `libbergamot_bridge.so` (`arm64-v8a`) distributed as part of **Voice2Voice AI** (`com.voice2voice.ai`, v0.1.0), in accordance with MPL-2.0 Section 3.2(a).

## Upstream Provenance
- **Upstream Repository:** `mozilla/translations` (`third_party/bergamot-translator` / `inference` module)
- **Pinned Upstream Commit:** `69c16b73f5e907466799d79e14b8df2241479c41`
- **License:** Mozilla Public License Version 2.0 (see `LICENSE` / `bergamot/LICENSE-MOZILLA-TRANSLATIONS.txt`; no Exhibit B)
- **Local Modifications:** Documented in `PATCHES.md` (3 Android NDK r27d compatibility edits)

## Repository Layout
```text
.
├── LICENSE                          # MPL-2.0 license text
├── MPL2_BUILD_AND_COMPLIANCE.md     # Full toolchain, build flags & LGPL-2.1 exclusion notes
├── NOTICE.txt                       # Third-party subcomponent attributions for Bergamot
├── PATCHES.md                       # Upstream commit & NDK compatibility patches
├── bergamot/
│   ├── LICENSE-MOZILLA-TRANSLATIONS.txt
│   ├── PATCHES.md
│   └── inference/                   # Modified Bergamot translator C++ source tree
└── bridge/
    ├── bergamot_bridge.h            # C ABI wrapper header
    ├── bergamot_bridge.cpp          # C ABI wrapper (uses ssplit-mode: wrapped_text)
    └── bergamot_bridge_build/
        └── CMakeLists.txt           # Standalone ARM64 CMake build (16 KB page aligned)
```

## Exclusion of LGPL-2.1 `nonbreaking_prefixes`
`bridge/bergamot_bridge.cpp` configures Bergamot with `ssplit-mode: wrapped_text` and does not embed, link, package, or execute `ssplit-cpp`'s LGPL-2.1 `nonbreaking_prefixes` files in `libbergamot_bridge.so`.

## Scope Notice
This repository contains **only** the open-source MPL-2.0 Bergamot translation engine source tree and its C wrapper bridge (`libbergamot_bridge.so`). It intentionally excludes application UI/service source code, prebuilt binaries, translation language packs, and automatic speech recognition (ASR) weights.

## Reproducible Android `arm64-v8a` Build
See `MPL2_BUILD_AND_COMPLIANCE.md` for exact Android NDK `27.3.13750724` (Clang `18.0.4`) CMake/Ninja build commands (`-DANDROID_ABI=arm64-v8a`, `-DANDROID_PLATFORM=android-26`, `-DANDROID_STL=c++_shared`, `-Wl,-z,max-page-size=16384`).
