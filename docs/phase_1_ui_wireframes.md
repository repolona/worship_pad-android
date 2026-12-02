# Phase 1 UI & Screen Wireframes

## 1. Screens
- **Live Player:** Current setlist/song, key & mode (Major/Minor), BPM, Play/Pause/Stop transport, crossfade indicator, and active layer summary (2–3 initial, up to 4–6).
- **Layer Mixer:** Per-layer fade, pan, reverb, sample selection (WAV/MP3/OGG/FLAC), and layer count scaling (2–3 up to 4–6).
- **Setlists & Song Manager:** Create/manage setlists, reorder songs, save key and BPM per song, and load song into player.
- **Settings & Audio Library:** Manage local WAV/MP3/OGG/FLAC files, offline status, and core audio settings.

## 2. Live Player Sketch
```text
+-------------------------------------------------------------------+
| [Setlist] Song: Opening Song       Key: G Major        100 BPM    |
| [Mixer]   [Setlists]  [Settings]                  [Offline]       |
+-------------------------------------------------------------------+
| KEYS: [C] [C#] [D] [D#] [E] [F] [F#] [G*] [G#] [A] [A#] [B]       |
| MODE: ( Major* )  ( Minor )           CROSSFADE: [ Smooth ]       |
+-------------------------------------------------------------------+
| TRANSPORT:     [ PLAY / PAUSE ]         [ STOP (Guarded) ]        |
+-------------------------------------------------------------------+
| LAYERS (2-3 init / up to 4-6):                                    |
| L1: Pad A   [Fade] [Pan] [Reverb]                                 |
| L2: Pad B   [Fade] [Pan] [Reverb]                                 |
+-------------------------------------------------------------------+
```
