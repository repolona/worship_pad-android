# Device & Stage Test Matrix (Phase 1)

## 1. Hardware & OS Coverage
- Test across multiple Android phones and tablets (varying screen sizes, OEM audio stacks, and Android versions) using native NDK/CMake/Gradle builds.

## 2. Live-Stage & Offline Scenarios
- **Offline mode:** Airplane mode / network disabled during setlist creation, song reordering, key/BPM saving, and pad playback.
- **Background & lock screen:** Screen locked and switching to other apps while active pad playback runs via foreground service.
- **Audio routing:** Switching between built-in speakers, wired output/headphones, and Bluetooth routes without audio-thread stalls or crashes.
- **Sustained soak test:** Extended playback (e.g., 30–60+ minutes) across 2–6 layers with fades, pan, reverb, and crossfades.
