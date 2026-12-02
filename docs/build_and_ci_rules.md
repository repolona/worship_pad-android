# Gradle, CMake & NDK Build Rules for Worship Pads (Phase 1)

Use this reference note when working on Android build configuration, native C++ compilation, or CI/CD APK packaging in Aider with DeepSeek V4 Pro on Ubuntu 26.04 LTS.

## 1. Native & Gradle Toolchain Rules
- Build Android packages (APKs) and native shared libraries (`.so`) using Gradle and the Android NDK CMake toolchain (`android.toolchain.cmake`) with Ninja/CMake—never rely on host MinGW or 32-bit MSYS2 compilers for Android targets.
- Keep `ANDROID_HOME` / `ANDROID_SDK_ROOT` and `ANDROID_NDK_HOME` paths clean and reproducible across local builds and CI/CD runs.
- Verify compilation with targeted Gradle commands (such as `./gradlew assembleDebug`) after editing build files, JNI/C++ bindings, or core modules.

## 2. Phase 1 Build & Release Discipline
- Keep Phase 1 focused on the worship pad engine (2–3 layers scaling up to 4–6, WAV/MP3/OGG/FLAC playback, per-layer fade/pan/reverb, key/preset crossfades, play/pause/stop, foreground service, and offline setlists) without pulling deferred MIDI/SoundFont/sequencer/controller dependencies into Phase 1 builds.
- Never commit keystores, signing passwords, or API credentials to Git; pass secrets via environment variables or CI/CD secret stores.
