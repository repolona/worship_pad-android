# Worship Pads (Phase 1)

## Project Details
An offline-first Android Worship Pad application built for live-stage use. Phase 1 focuses on a low-latency pad engine with 2–3 initial layers scaling up to 4–6 layers, WAV/MP3/OGG/FLAC playback, per-layer fade, pan, reverb, key/preset crossfades, play/pause/stop transport, foreground service continuity, and offline setlists (song ordering, key, and BPM). SoundFont (.sf2), MIDI playback/looping, sequencers, and USB/Bluetooth MIDI controllers are deferred to later phases.

## Build Environment
- **Host OS:** Headless Ubuntu 26.04 LTS server (with GitHub repository cloning and CI/CD APK build support).
- **Android Build Toolchain:** Android SDK, Android NDK, CMake (`android.toolchain.cmake`), and Gradle.
- **Coding Agent:** Aider CLI paired with the DeepSeek V4 Pro API.

## Technologies & Repository Layout
- **Core Stack:** Native C++ (Oboe audio library) for real-time pad mixing/DSP, paired with Android/Kotlin foreground service, offline local storage, and live-stage UI.
- **`AGENTS.md` (repo root):** Core Phase 1 scope boundaries, real-time audio safety rules, and Aider token discipline.
- **`docs/`:** Concise specification, architecture and data model, readiness checklist, UI wireframes, audio/loop asset guidelines, test matrix, C++ DSP rules, Android service/storage rules, and Gradle/CMake/NDK build rules.
