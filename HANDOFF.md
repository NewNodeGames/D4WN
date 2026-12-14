# HANDOFF - D4WN

## State (v0 skeleton)
- Desktop app on Tracktion Engine 3.5 (GPL-3.0) + JUCE 8; builds on Linux locally (CI: Linux + Windows, Mac with label `mac`).
- Views: BEAT (channel rack + playlist, split), TRACK (arrangement + key editor), MIX (strips + MASTER with MASTERING slot).
- Default song: BEAT track (step clip, 8 drum sounds synthesised at first start into Documents/D4WN/Kit) + SYNTH track (4OSC, 4 bars of chords).
- Plugins: PLUGINS button opens the scanner; SWTD plugins (manufacturer swtdr34mz) are listed first in every menu; STR34M1X goes on the master automatically when found.
- BEGINNER / PRO card at every new song (stored in the song); PRO button switches.
- Look: dark SWTD studio palette (HERZRASEN), Fira Sans, rubber caps with inner glow, knobs from the plugins' Art.cpp.
- Screenshots without a window: `D4WN --shot out.png <0|1|2> [w h] [start|beginner|select]`.

## Open / next
- docs/ROADMAP.md is the plan for the week (features from FL/Ableton/Bitwig/Cubase, complaints, 3 USPs, 5 wow features).
- Not yet tested with real audio/MIDI hardware or real SWTD plugins (no display/audio here) - needs a Windows test build.
- Next steps: master safety limiter, per-step lanes in the channel rack, clip launcher view, audio recording/waveforms, sends + VCA, save/load check, release workflows (automerge/auto-release copied from SCHALL-RAUM once the first release is near).

## Build
```
tools/get_engine.sh deps/tracktion_engine
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DDAW_TE_DIR=$PWD/deps/tracktion_engine
cmake --build build -j
```
