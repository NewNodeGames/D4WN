# Changes

## Unreleased
- Controllers work when plugged in: pads play the selected drum machine's voices in order, 8 knobs follow the selected track's most important knobs (cutoff, resonance, envelope ...) with pick-up, no jumps
- Launchkey MK4 is switched into its DAW mode by itself; MPK mini and nanoKONTROL2 known; any other controller learns its knobs by turning them once (kept per controller)
- On a SWTD drum machine the knobs follow the last pad hit: its voice's own knobs
- An MPE keyboard next to the controller stays untouched
- PUMP on every track (mixer): ducks in time like a sidechained kick, no routing; rate 1/1-1/16, shapes SOFT/HARD/CLUB, one click for all synth tracks
- Plugin shelf: INSTRUMENTS / EFFECTS, favourites and your own folders (drag a plugin onto a folder), hide plugins you never use; every plugin menu shows your folders first
- Effects can be dragged from the shelf onto a track
- Save As (Ctrl+Shift+S); the first save asks for a name instead of writing "Untitled"
- Asks before closing, opening or starting a new song with unsaved changes
- Autosave every two minutes; after a crash the song is offered back at the next start
- The window remembers its size, place and maximised state on any screen
- Graphics fallback: D4WN_NO_GL=1 for drivers that draw black
- MOD (TRACK, lower zone): LFO, STEPS, RANDOM, FOLLOW and KEYS modulators that move any knob of a track by their own amount, like Bitwig; in the song and in the export
- LIVE: REC SONG turns a performance into an arrangement with sections; CAPTURE keeps the last minutes you played; MUTATE makes a clip variation; a scene can switch the CHORD MODE set; PERFORM pads learn controller pads (right-click)
- LIVE: PERFORM pads on the whole mix (FILTER, STUTTER, TAPE STOP, ECHO, WASH, RISER, hold to play, in time); scenes keep a mix, SCENE MORPH fades between two, a scene's mix glides in over bars; FLOW: a scene plays for its bars and hands over to the next, a random one, any scene or stop, drawn as arrows
- CHORD MODE (CHORDS button or F6): eight chords of a set on the white keys under the split, the melody above always fits (FOLLOW: SCALE or CHORD); takes record what you heard and write the chord track; ten sets by mood, your own as files to share, a few hidden behind codes
- VCA faders: right-click a track name in the mixer, VCA, New VCA; the VCA moves all its tracks together
- Chord track: chords over the song (double-click), a chord clip with smooth voicings from them, and MIDI clips fitted to them
- Instruments on the right as big icons: click for a new track, drag onto a track to swap
- The bug button sends reports straight into the Discord bug-reports forum
- Channel EQ without crackle when you drag it
- Arrangement and piano roll: select more (ctrl+drag frame, ctrl+A), edit menus and shortcuts like Cubase
- Arranger lane: song sections that loop, duplicate, swap and delete with everything in them
- SWTD Link: our drum machines name the BEAT rack's lanes, lock their own knobs per voice and hand over their pattern
- First skeleton: BEAT, TRACK and MIX views, BEGINNER/PRO start, mastering slot on the master, SWTD plugins first in every menu.
