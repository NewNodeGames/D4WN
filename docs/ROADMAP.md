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

## Three views (in place, v0)
- **BEAT** (F1): channel rack / step sequencer on top, playlist below, split (FL Studio).
- **TRACK** (F2): arrangement with track headers, key editor as the lower zone (Cubase).
- **MIX** (F3): mixer with a fixed **MASTERING** section on the master; STR34M1X is built in when installed.
- **RIG** (F4): DAWless - W1R3D's device library, each device a hardware track (MIDI out + channel, audio return, latency), clock out per port, import of W1R3D setups.
- **Start screen**: what do you want to make + BEGINNER/PRO, switchable any time.
- **R3W1ND** button: the last 2 minutes of every input are always kept and turned into clips on demand.
- **Bug report** button: straight into the Discord forum via a small relay (tools/bug-relay).
- **Ear protection** on the master: NaN/Inf to silence, DC blocker, brickwall at -3 dBFS (tested).

## What we take from the big four
| From | Feature | Status |
|---|---|---|
| FL Studio | Channel rack step sequencer, paint by dragging, 16/32 steps | v0 |
| FL Studio | Per-step graph lanes: velocity, pan, pitch, gate, **probability**, swing per channel | planned |
| FL Studio | Pattern clips in the playlist, ghost notes, strum/arp/chop tools in the piano roll | planned |
| Ableton | **Clip launcher** (session grid with scenes) next to the arrangement, follow actions, launch quantise | planned |
| Ableton | Warping, groove pool, Link | planned |
| Bitwig | **Unified modulation**: LFOs/envelopes/macros dropped onto any parameter, also of plugins | planned |
| Bitwig | Note expressions / native MPE, multi-out instruments set up in one click | planned |
| Bitwig | Modular device (FR4NKY as D4WN's Grid) | idea |
| Cubase | Lower-zone key editor, inspector | v0 (key editor) |
| Cubase | Chord track, arranger track, track versions, lanes and comping, VCA faders, folder tracks | planned |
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
5. **Song time machine**: every change is kept; scrub through the history of a song like a timeline, compare versions A/B, go back to how it sounded yesterday.

## Never again: bugs our plugins had, designed out of D4WN
- Hang when closing (fonts/images/threads in statics) → shared resources released on shutdown, nothing static with a destructor.
- First window too big / saved size bigger than the screen → first size max 85 % of the screen, saved size clipped to the screen.
- GUI load when nothing plays → timers repaint only on change.
- File dialogs blocking (Cubase) → all dialogs asynchronous.
- Ear safety: NaN/Inf, DC and runaway feedback → master safety limiter at -3 dBFS before the output (planned, before the first release).
- Envelope/timing maths with fast approximations → engine maths in double/expf only.
- Version wrong in file names / title → version from VERSION, shown in the title bar.
