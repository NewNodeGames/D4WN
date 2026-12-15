# D4WN roadmap

D4WN: the DAW you make music in until the sun comes up. Free, from SWTDR34MZ, with every SWTD instrument and effect built in.

## How D4WN is laid out (UX rules)
- **Start like GarageBand, grow into Cubase.** A new song asks one thing: what do you want to make (BEATS, SYNTHS, VOICE, GUITAR/BASS, HARDWARE) and how much do you want to see (BEGINNER/PRO). D4WN builds the tracks and shows only those workspaces. Everything else can be added later.
- **One job per area, left to right:** who we are, transport (one joined group), where we are (display), workspaces (one segmented control in the middle), the rarely needed things on the right (bug report, PRO, FILE, SETUP in menus).
- **No floating-window chaos** (a classic FL Studio and Cubase complaint): workspaces are full views, editors live in the lower zone; only plugin editors float.
- **Nothing important hides in right-click menus** (FL complaint): right-click is only a shortcut for something that is also visible.
- **Same gestures everywhere:** drag up/down for values, double-click resets, wheel adjusts, shift is fine control, right-click shows options.
- **Laptop first:** works from 1100 x 680, nothing runs off the edge, targets at least 24 px, every workspace on a key (F1-F4, Space, R).
- **Elektron ideas where they make things faster:** per-step locks and trig conditions (probability, every Nth time) in the step sequencer, one screen per job, few buttons that do a lot.
- **Things users have asked for for years and still don't have:** a hover help line that says what is under the mouse (Bitwig/Ableton), an arranger/chord track in a pattern DAW (Ableton/FL), plugin scanning that can't crash the app (all of them), honest licensing (Cubase dongle/activation) - D4WN has all of these on its list, the licence is simply: free.

## One main view (in place)
- **TRACK** (F1) is the main view: tool bar (keys 1-8: arrow, range, scissors, glue, eraser, zoom, mute, pencil; SNAP, grid with triplets, Q, COLOUR, FOLLOW, IDEA), arranger, chord lane, groups, takes, automation.
- **The lower zone has tabs** (Cubase's MixConsole / Editor / Drum Machine ...): MIX, EDIT, DRUMS, SAMPLER, CHORDS, REMOTE, MODS, PLUGIN. Double-click a tab: big.
- Top bar: TRACK, BEAT, LIVE | MIX. BEAT and MIX open their tab big. **LIVE** (F5) is the clip launcher for the stage.
- **RIG** (DAWless) stays in the code, hidden until it is ready.
- **Start screen**: what do you want to make + BEGINNER/PRO, switchable any time.
- **R3W1ND** button: the last 2 minutes of every input are always kept and turned into clips on demand.
- **Bug report** button: straight into the Discord forum via a small relay (tools/bug-relay).
- **Ear protection** on the master: NaN/Inf to silence, DC blocker, brickwall at -3 dBFS (tested).
- **One look**: the SWTD knob (segment ring), segment faders, flat two-colour buttons everywhere.

## What we take from the big four
| From | Feature | Status |
|---|---|---|
| FL Studio | Channel rack step sequencer, paint by dragging, 16/32 steps, several drum racks, every drum to its own channel | done |
| FL Studio | Per-step lanes: velocity, chance, length, pan, pitch; swing per lane; sound locks per step | done |
| FL Studio | Pattern clips in the playlist, ghost notes, strum/arp/chop tools in the piano roll | partly (pattern clips, ghost notes) |
| Ableton | **Clip launcher** (LIVE: session grid with scenes) | done |
| Ableton | Time stretch (alt + clip edge), swing for MIDI clips; groove pool, Link | partly |
| Bitwig | **Unified modulation** (MODS): LFOs, steps, random, follow onto any parameter, also of plugins | done |
| Bitwig | Track presets; note expressions / native MPE, multi-out in one click | partly (track presets) |
| Bitwig | Modular device (FR4NKY as D4WN's Grid) | idea |
| Cubase | Lower zone with tabs, key editor (fold, step input), inspector, tools 1-8 | done |
| Cubase | Chord track, arranger track, lanes and comping, VCA faders, groups (folder + channel), fades and clip gain, time machine; track versions | done (track versions open) |
| Cubase | Expression maps, pitch editing of audio, Control Room (cue mixes, monitoring) | later |

## The biggest complaints about each, and how D4WN avoids them
**FL Studio**
1. Routing is complex and sends/sidechains break easily → routing as cables you see in the MIX view, sidechain = drag a track onto a plugin.
2. Important functions hidden deep in right-click menus → every function has a visible place; right-click only as a shortcut.
3. Weak audio editing → Cubase-style audio editor in TRACK.
4. CPU load, stutter on weaker machines → no GUI load when nothing moves (built in from v0), freeze per track.
5. Features feel bolted on → one design system across all views and all SWTD plugins.

**Ableton Live**
1. No arranger/marker structure for whole songs → arranger track with sections (Intro, Drop …) that can be re-ordered.
2. Mouse-heavy, few shortcuts → everything on keys, shown in tooltips; mappable.
3. Pricey Suite upgrades → D4WN is free.
4. Only one project open at a time → two songs side by side, drag clips across.
5. Limited mixer → full mixer view with inserts, sends, VCA, mastering.

**Bitwig**
1. Basic workflows and industry standards neglected (recording, audio editing) → Cubase-grade recording and editing from the start.
2. No VCA faders → VCA in the mixer.
3. Multi-out / multitimbral routing awkward → one-click multi-out (our drum machines already have OUTS).
4. Graphics engine feels heavy → light GUI, repaint only what changes.
5. Pricing/upgrade plan, no public roadmap → free, roadmap public (this file), Discord.

**Cubase**
1. GUI regressions: tiny text, flat grey that is hard to read → large, high-contrast print, dark SWTD look, one glow colour.
2. No proper UI scaling on the Mac → free scaling on every OS.
3. Licensing hassle (dongle, online activation) → no licence, no account, works offline.
4. Overwhelming for beginners → BEGINNER mode.
5. Control Room / MixConsole redesigns made things harder → mixer stays one clear view; layout only changes with a good reason.

## Three things nobody else has
1. **Built for DAWless artists.** Hardware synths are first-class tracks: latency measured and compensated automatically (SYNC0P), sidechain for gear without compressor (PUMP3), patch recall (HW LINK / 0MN1), external clock and the DAWless hub (BR41NROD) built in.
2. **Beginner and Pro in the same song.** Start simple, switch to PRO when you are ready, nothing to re-learn and no project to convert.
3. **Every SWTD instrument inside.** All our synths, drum machines and effects, listed first everywhere, with our sound philosophy: no preset flood, Init + SIGNATURE presets to learn from, sounds shared on Discord.

## Five features to blow people away
1. **Never lose an idea** (R3W1ND): D4WN keeps recording every MIDI and audio input in the background. Played something great without pressing REC? Pull the last minutes into the song.
2. **Your mix on your phone** (STR34M1X): scan a QR code, hear the master live on the phone or in the car while you keep working; the phone doubles as a remote.
3. **Play with your hands** (H4ND): webcam gestures as controller for automation and live tweaks.
4. **Sounds like …**: drop a reference sound, D4WN finds the closest settings on an SWTD synth (R3PL1C4 / C0PYC4T engine).
5. **Song time machine**: every save keeps the version before (FILE > Time machine, the last 10). Next: a timeline to scrub and A/B compare.

## Never again: bugs our plugins had, designed out of D4WN
- Hang when closing (fonts/images/threads in statics) → shared resources released on shutdown, nothing static with a destructor.
- First window too big / saved size bigger than the screen → first size max 85 % of the screen, saved size clipped to the screen.
- GUI load when nothing plays → timers repaint only on change.
- File dialogs blocking (Cubase) → all dialogs asynchronous.
- Ear safety: NaN/Inf, DC and runaway feedback → master safety limiter at -3 dBFS before the output (in place, tested).
- Envelope/timing maths with fast approximations → engine maths in double/expf only.
- Version wrong in file names / title → version from VERSION, shown in the title bar.
