# Phase 1 Concise Specification — Offline Android Worship Pad

## 1. Core Goal
Build an offline-first Android Worship Pad application for live stage use, developed on Ubuntu 26.04 LTS with Aider and DeepSeek V4 Pro.

## 2. Phase 1 In-Scope Features
- **Audio Engine & Formats:** Low-latency native audio output via Oboe with **WAV, MP3, OGG, and FLAC** playback.
- **Multi-Layer Pad Mixer:** **2–3 initial layers** scaling up to **4–6 simultaneous layers**, with **play / pause / stop**, **per-layer fade**, **per-layer pan**, **reverb**, and **key/preset crossfades** across **12 musical keys** and **Major/Minor modes**.
- **Setlists & Offline Workflow:** Create/manage setlists, reorder songs, save **key** and **BPM** per song, and operate reliably **offline** and in the **background/foreground** with zero internet requirement during live playback.

## 3. Deferred Features (Keep Spec/Interfaces Ready, Do Not Implement in Phase 1)
- Internal SoundFont (`.sf2`) synthesizer and custom SoundFont import.
- MIDI file playback (whole-file and A–B section looping) and external MIDI output.
- Chord progression builder and piano-roll/note sequencer.
- USB and Bluetooth MIDI input/output controllers.
