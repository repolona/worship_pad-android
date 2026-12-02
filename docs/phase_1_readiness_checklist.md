# Phase 1 Readiness Checklist

## 1. Repository & Toolchain
- [ ] `AGENTS.md` at repository root and reference docs organized under `docs/`.
- [ ] Android SDK, NDK, CMake, and Gradle verified on Ubuntu 26.04 LTS (no MSYS32/MinGW toolchain).
- [ ] DeepSeek API key configured locally/in environment and excluded from Git commits.

## 2. Core Pad Engine & DSP
- [ ] WAV, MP3, OGG, and FLAC decoding and looping verified.
- [ ] 2–3 layers scaling up to 4–6 layers with seamless loop boundaries (no clicks/pops).
- [ ] Play/pause/stop, per-layer fade, pan, reverb, and key/preset crossfades working smoothly.

## 3. Setlists, Offline & Stage Stability
- [ ] Setlists create/manage, reorder songs, and save key and BPM per song locally.
- [ ] Works offline (airplane mode / no network) and continues in foreground service during screen lock, app switch, and audio route changes.
- [ ] Deferred MIDI, SoundFont, sequencer, and MIDI controller features kept out of Phase 1 implementation.
