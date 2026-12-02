# Android Foreground Service, Offline Storage & Setlist Rules (Phase 1)

Use this reference note when working on Android lifecycle, background playback, local storage, or setlist management in Aider with DeepSeek V4 Pro.

## 1. Foreground Playback & Stage Continuity
- Run active pad playback through a dedicated Android foreground service so audio continues when the screen locks or the user switches apps.
- Handle audio focus changes and audio output route switches (built-in speaker, wired headphones/output, Bluetooth) predictably without crashing or losing state.
- Keep UI screens (Live Player, Layer Mixer, Setlists, Settings) decoupled from direct audio engine execution by routing state and commands through the session/service layer.

## 2. Offline-First Storage & Setlists
- Store setlists, song entries (order, musical key, major/minor mode, BPM, pad preset reference), and imported audio assets (WAV, MP3, OGG, FLAC) locally with zero network requirement for live playback.
- Preserve clean extension slots for deferred features (SoundFont, MIDI playback/A–B looping, chord/piano-roll sequencers, USB/Bluetooth MIDI) without implementing them in Phase 1.
