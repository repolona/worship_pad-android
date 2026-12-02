# Architecture & Local Data Model (Phase 1)

## 1. Modular Layer Boundaries
- **UI Layer (Live Player, Layer Mixer, Setlists, Settings):** Sends commands and renders state; never runs audio DSP or blocks on I/O.
- **Foreground Playback Service & Session Controller:** Owns active session/transport state, foreground continuity across screen lock/app switch, audio focus, and output route transitions (speaker, wired/headphones, Bluetooth).
- **Native Audio Engine (Oboe / C++):** Mixes 2–6 pad layers, decodes/loops WAV/MP3/OGG/FLAC buffers, applies per-layer fade/pan/reverb and key/preset crossfades using lock-free parameter updates.
- **Extension Interfaces (Deferred):** Clean boundary hooks for future SoundFont (`.sf2`), MIDI playback/A–B looping, chord/piano-roll sequencer, and USB/Bluetooth MIDI controllers without implementing them in Phase 1.

## 2. Offline-First Local Data Model
- **AudioAsset:** `id`, `title`, `format` (`WAV` | `MP3` | `OGG` | `FLAC`), `localFileUri`, `loopStartMs`, `loopEndMs`.
- **PadLayerConfig:** `layerIndex` (`1..6`), `audioAssetId`, `enabled`, `volume`, `pan`, `reverbSend`, `fadeInMs`, `fadeOutMs`.
- **PadPreset:** `id`, `name`, `key`, `mode` (`major` | `minor`), `layers[]`, `crossfadeMs`.
- **SetlistSong:** `id`, `title`, `sortOrder`, `key`, `mode`, `bpm`, `padPresetId`.
- **Setlist:** `id`, `name`, `songs[]`.
