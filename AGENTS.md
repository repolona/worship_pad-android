# AGENTS.md — Repository Rules for Worship Pads (Phase 1)

This repository builds an offline-first Android Worship Pad application for live-stage use on Ubuntu 26.04 LTS using Aider and DeepSeek V4 Pro.

## 1. Phase 1 Scope Boundary
- **Build in Phase 1:** Low-latency native C++ pad engine (Oboe), 2–3 initial audio layers scaling up to 4–6 layers, WAV/MP3/OGG/FLAC playback, per-layer fade/pan/reverb, key/preset crossfades, play/pause/stop transport, foreground playback service, and basic offline setlists (create/manage setlists, reorder songs, save key and BPM per song).
- **Defer to later phases:** Internal SoundFont (.sf2) synthesis, MIDI file playback, whole-file and A–B MIDI looping, chord/piano-roll sequencers, and USB/Bluetooth MIDI controllers. Keep clean extension interfaces where specified in `docs/architecture_and_data_model.md`, but do not implement deferred features in Phase 1.

## 2. Real-Time Audio & Android Guardrails
- **No audio-thread blocking:** Never allocate memory, acquire locks, perform file/disk I/O, or call JNI/Android framework APIs inside the real-time Oboe audio callback.
- **Lock-free parameter updates:** Pass UI/service changes (gain, pan, reverb, fade, crossfade, transport) to the audio engine via lock-free queues or atomic state.
- **Offline & stage reliability:** Keep all setlists, presets, and imported audio assets local on-device with zero network requirement during playback; support background/foreground service continuity.

## 3. Reference Documents (in `docs/`)
- `docs/phase_1_concise_spec.md` — Concise Phase 1 feature targets, audio formats, and scope boundaries.
- `docs/architecture_and_data_model.md` — Modular layers, offline-first data entities, and deferred module hooks.
- `docs/phase_1_readiness_checklist.md` — Pre-development checks and build/device verification gates.
- `docs/phase_1_ui_wireframes.md` — Stage-focused screen structure and layout notes.
- `docs/audio_and_loop_asset_guidelines.md` — Loop sample preparation, format rules, and crossfade/seam notes.
- `docs/device_and_stage_test_matrix.md` — Hardware, offline, background, and audio-route test matrix.
- `docs/cpp_dsp_rules.md` — Real-time Oboe callback safety, lock-free updates, and 2–6 layer pad mixing/DSP rules.
- `docs/android_service_storage_rules.md` — Foreground service, audio routing/focus, offline local storage, and setlist rules.
- `docs/build_and_ci_rules.md` — Gradle, CMake, and Android NDK (`android.toolchain.cmake`) build and CI/CD rules.

## 4. Aider & Token Discipline
- Keep edits scoped to the requested task and avoid unsolicited refactoring across unrelated files.
- Only request or inspect files needed for the current step; prefer concise diffs and clear explanations.
- Verify changes against Gradle/CMake/NDK build commands when build files or code are modified.
