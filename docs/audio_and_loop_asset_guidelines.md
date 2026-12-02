# Audio & Loop Asset Guidelines (Phase 1)

## 1. Supported Formats
- Support **WAV, MP3, OGG, and FLAC** local audio assets for worship pad playback.
- Store imported assets locally on-device so playback works completely offline.

## 2. Loop & Crossfade Hygiene
- Prepare loopable pad samples with clean start/end points and explicit loop metadata (`loopStartMs`, `loopEndMs`) to prevent clicks or pops at loop boundaries.
- Use smooth fade envelopes and key/preset crossfades when transitioning layers, presets, or keys.
- Avoid decoding heavy files or performing disk I/O inside the real-time audio render callback.
