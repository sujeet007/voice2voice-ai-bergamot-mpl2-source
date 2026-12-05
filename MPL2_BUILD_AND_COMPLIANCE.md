# Voice2Voice AI — MPL-2.0 Corresponding Source Archive (Stage M2.5F)

## Status Notice (Release Blocker)
- **Publication Status:** **UNPUBLISHED (Local Compliance Archive Only)**
- No public hosting URL exists yet. Prior to any public or store distribution of the Android APK, this exact corresponding source archive must be hosted publicly at an explicit URL disclosed in the app's notices (MPL-2.0 Section 3.2(a) / Section 1.12).
- **Separate Non-MPL Blocker:** Commercial redistribution rights for `zh_asr` (`csukuangfj/sherpa-onnx-streaming-zipformer-zh-int8-2025-06-30` / `yuekai/icefall-asr-multi-zh-hans-zipformer-large`) remain **UNRESOLVED** pending upstream response.

## Covered Software Identification
- **Upstream Repository:** `mozilla/translations` (`third_party/bergamot-translator` / `inference` module)
- **Pinned Upstream Commit:** `69c16b73f5e907466799d79e14b8df2241479c41`
- **License:** Mozilla Public License Version 2.0 (MPL-2.0), without Exhibit B (`Incompatible With Secondary Licenses`)
- **Compiled Shared Library:** `libbergamot_bridge.so` (`arm64-v8a`)

## Archive Contents
1. `bergamot/LICENSE-MOZILLA-TRANSLATIONS.txt` — Exact upstream MPL-2.0 license text
2. `bergamot/PATCHES.md` — Exact local Android NDK compatibility patches applied on top of upstream commit `69c16b73f5e907466799d79e14b8df2241479c41`
3. `bergamot/inference/` — Complete modified Bergamot translator C++ source tree used to build `libbergamot_bridge.so`
4. `bridge/bergamot_bridge.h` and `bridge/bergamot_bridge.cpp` — C bridge wrapper exposing translation APIs to JNI (`libvoice2voice_jni.so`)
5. `bridge/bergamot_bridge_build/CMakeLists.txt` — Standalone CMake build definition linking `bergamot-translator-source`, `log`, and `z` with 16 KB ELF alignment (`-Wl,-z,max-page-size=16384`)

## LGPL-2.1 Exclusion (`ssplit-cpp` `nonbreaking_prefixes`)
- `bergamot_bridge.cpp` configures Bergamot with `ssplit-mode: wrapped_text` and does not embed, package, or execute `ssplit-cpp`'s LGPL-2.1 `nonbreaking_prefixes` files.
- `nonbreaking_prefixes` data files are excluded from runtime distribution and APK assets.

## Reproducible Android ARM64 Build Instructions
### Toolchain & Prerequisites
- **Android NDK:** `27.3.13750724` (Clang `18.0.4`)
- **ABI:** `arm64-v8a`
- **Min SDK / Platform:** `android-26`
- **STL:** `c++_shared` (`libc++_shared.so`)
- **Build System:** CMake + Ninja

### Configure & Build Commands
From a working directory where `bergamot/` is extracted at `<ROOT>/third_party/bergamot` and `bridge/` files are placed at `<ROOT>/`:

```powershell
cmake -S "<ROOT>/bridge/bergamot_bridge_build" `
      -B "<BUILD_DIR>" `
      -G Ninja `
      -DCMAKE_TOOLCHAIN_FILE="$env:ANDROID_SDK_ROOT/ndk/27.3.13750724/build/cmake/android.toolchain.cmake" `
      -DANDROID_ABI=arm64-v8a `
      -DANDROID_PLATFORM=android-26 `
      -DANDROID_STL=c++_shared `
      -DCMAKE_BUILD_TYPE=Release
cmake --build "<BUILD_DIR>" --target bergamot_bridge
```

### Verification Checks
- Confirm `libbergamot_bridge.so` links `libc++_shared.so`, `libz.so`, `liblog.so` and uses `PT_LOAD` alignment compatible with 16 KB pages (`llvm-objdump -p libbergamot_bridge.so`).
