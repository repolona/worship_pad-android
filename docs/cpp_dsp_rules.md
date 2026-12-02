# C++ DSP & Oboe Real-Time Audio Rules (Phase 1)

Use this reference note when working on native C++ audio playback, looping, fades, crossfades, panning, and reverb in Aider with DeepSeek V4 Pro.

## 1. Real-Time Callback Safety
- Never allocate memory (`new`, `malloc`, `std::vector` push/resize, string formatting) inside the Oboe audio callback.
- Never acquire mutexes, locks, or condition variables that can block or cause priority inversion on the audio thread.
- Never perform file reads/writes, asset decoding, logging, or JNI/Android calls inside the audio callback.
- Communicate parameter changes (layer gain, pan, reverb send, fade durations, crossfade triggers, play/pause/stop) from UI or service threads via lock-free queues or atomic values.

## 2. Multi-Layer Pad Mixing, Looping & Crossfades
- Support 2–3 simultaneous pad layers initially and scale up to 4–6 layers cleanly.
- Handle seamless loop boundaries using pre-loaded/decoded sample buffers and explicit loop start/end sample positions to avoid clicks or pops.
- Apply per-layer fade envelopes (fade-in/fade-out), per-layer stereo pan, reverb send/processing, and smooth key/preset crossfades without buffer overruns or dropouts.
- Keep audio format decoding (WAV, MP3, OGG, FLAC) decoupled from the real-time render loop.

## 3. Scope Discipline
- Stay focused on Phase 1 worship pad DSP and transport; do not pull SoundFont (`.sf2`), MIDI file/A–B looping, sequencers, or MIDI controllers into Phase 1 audio code.
