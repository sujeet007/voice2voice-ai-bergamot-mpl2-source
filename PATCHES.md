# Minimal Upstream Compatibility Patches (`mozilla/translations` @ `69c16b73f5e907466799d79e14b8df2241479c41`)

Only three minimal compatibility edits were applied for offline Windows-hosted Android NDK r27d (`arm64-v8a`) CMake/Ninja cross-compilation:

1. **`inference/marian-fork/src/CMakeLists.txt` (`marian_version` / `git_revision.h`)**:
   - Guarded `.git` file read with `if(EXISTS "${MARIAN_GIT_DIR}") ... else() file(WRITE .../common/git_revision.h ...) endif()` so sparse source builds without `.git` configure cleanly.
2. **`inference/3rd_party/ssplit-cpp/cmake/FindPCRE2.cmake` (`ExternalProject_Add`)**:
   - Forwarded `-G "${CMAKE_GENERATOR}"`, `"-DCMAKE_MAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}"`, and `-DANDROID_STL=${ANDROID_STL}` to `pcre2-10.39` so Windows NDK Ninja builds do not fall back to Visual Studio generator lookup.
3. **`inference/src/translator/CMakeLists.txt` (`bergamot-translator-source`)**:
   - Propagated `ARM FMA SSE` and `-flax-vector-conversions` (`PUBLIC`) on `aarch64|arm` targets so `inference/src/translator/*.cpp` compiles cleanly against `marian-fork/src/functional/operators.h` and `simd_utils.h`.
