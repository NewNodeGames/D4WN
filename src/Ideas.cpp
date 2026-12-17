/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
/* IDEA: "make me synthwave drums", "a dnb bass", "house chords" - a starting point you can edit, offline and free.
   Rules per genre (tempo, kick/snare places, hats, groove), the bass and chords follow the song's chord lane
   (A minor when there is none). AGAIN makes the next variation of the same idea. */
#include "Session.h"

namespace
{
struct Genre { const char* name; const char* keys; int bpmLo, bpmHi; const char* why; };
const Genre genres[] = {
    { "house",     "house deep garage",              120, 128, "four on the floor, clap on 2 and 4, open hats on the off-beat" },
    { "techno",    "techno industrial",              126, 140, "driving four on the floor, rumble and 16th hats, few snares" },
    { "synthwave", "synthwave synth wave retrowave 80s outrun", 85, 118, "big snare on 2 and 4, straight 8th hats, simple kick" },
    { "dnb",       "dnb drum bass jungle neuro liquid", 170, 176, "two-step: kick on 1 and the and of 3, snare on 2 and 4 at double speed" },
    { "hiphop",    "hiphop hip-hop boom bap rap lofi lo-fi", 80, 95, "lazy kick, snare on 2 and 4, swung hats" },
    { "trap",      "trap drill",                     130, 150, "half-time snare on 3, rolling hats, 808 kick on the off places" },
    { "trance",    "trance psy",                     136, 142, "four on the floor, off-beat open hats, rolling bass" },
    { "edm",       "edm electro bigroom pop dance",  124, 128, "four on the floor, claps on 2 and 4, build-ready" },
};

int findGenre (const String& t)
{
    for (int g = 0; g < (int) std::size (genres); ++g)
        for (auto& k : StringArray::fromTokens (genres[g].keys, " ", ""))
            if (t.containsIgnoreCase (k)) return g;
    return 0;
}

enum class Part { drums, bass, chords, melody };
Part findPart (const String& t)
{
    if (t.containsIgnoreCase ("bass") && ! t.containsIgnoreCase ("drum")) return Part::bass;
    if (t.containsIgnoreCase ("chord") || t.containsIgnoreCase ("pad") || t.containsIgnoreCase ("akkord")) return Part::chords;
    if (t.containsIgnoreCase ("melod") || t.containsIgnoreCase ("lead") || t.containsIgnoreCase ("arp") || t.containsIgnoreCase ("hook")) return Part::melody;
    if (t.containsIgnoreCase ("bass") && t.containsIgnoreCase ("drum") && ! t.containsIgnoreCase ("drum and bass") && ! t.containsIgnoreCase ("drum & bass")) return Part::bass;
    return Part::drums;
}
}

String Session::makeIdea (const String& text, int variation)
{
    if (edit == nullptr) return {};
    ideaClip = {};
    const int gi = findGenre (text);
    const auto& G = genres[gi];
    const Part part = findPart (text);
    Random rnd ((int64) (gi * 977 + (int) part * 131 + variation * 7919 + 1));
    const double start = std::floor (beatsNow() / 4.0) * 4.0;

    /* the song's chords at a beat (A minor without a chord lane) */
    auto chordAt = [this] (double b) {
        Chord fallback; fallback.root = 9; fallback.quality = 1;
        for (auto& c : chords()) if (b >= c.start && b < c.start + c.len) return c;
        return fallback;
    };
    /* genre progressions when the song has none: degrees over A minor */
    const int prog[4][4] = { { 0, 8, 3, 10 }, { 0, 5, 8, 7 }, { 0, 3, 5, 8 }, { 0, 10, 8, 10 } };
    const int* pr = prog[(gi + variation) % 4];
    auto rootAt = [&] (double b) { if (! chords().isEmpty()) return chordAt (b).root; return (9 + pr[((int) (b - start) / 4) % 4]) % 12; };
    auto minorAt = [&] (double b) { if (! chords().isEmpty()) return chordAt (b).quality == 1 || chordAt (b).quality == 4; return pr[((int) (b - start) / 4) % 4] == 0 || pr[((int) (b - start) / 4) % 4] == 5; };

    if (part == Part::drums)
    {
        auto* rack = newDrumRack();
        auto* sc = stepClip();
        if (rack == nullptr || sc == nullptr) return {};
        rack->setName (String (G.name).toUpperCase() + " DRUMS");
        auto p = sc->getPattern (0);
        p.setNumNotes (16);
        p.clear();
        auto hit = [&] (int lane, int step, int vel = 100) { if (lane < sc->getChannels().size()) { p.setNote (lane, step, true); auto v = p.getVelocities (lane); while (v.size() < 16) v.add (100); v.set (step, vel); p.setVelocities (lane, v); } };
        const bool fills = rnd.nextFloat() < 0.5f;
        for (int s = 0; s < 16; ++s)
        {
            switch (gi)
            {
                case 0: case 6: case 7:   /* house, trance, edm */
                    if (s % 4 == 0) hit (0, s, 115);
                    if (s % 8 == 4) hit (2, s, 105);
                    if (s % 4 == 2) hit (4, s, 90);
                    if (gi == 0 && s % 2 == 1 && rnd.nextFloat() < 0.5f) hit (3, s, 70);
                    break;
                case 1:                   /* techno */
                    if (s % 4 == 0) hit (0, s, 120);
                    hit (3, s, s % 2 ? 60 : 85);
                    if (s % 4 == 2 && rnd.nextFloat() < 0.6f) hit (4, s, 80);
                    if (s == 14 && fills) hit (6, s, 90);
                    break;
                case 2:                   /* synthwave */
                    if (s == 0 || s == 8 || (s == 10 && fills)) hit (0, s, 115);
                    if (s % 8 == 4) hit (1, s, 120);
                    if (s % 2 == 0) hit (3, s, s % 4 == 0 ? 90 : 70);
                    break;
                case 3:                   /* dnb */
                    if (s == 0 || s == 10 || (s == 7 && fills)) hit (0, s, 115);
                    if (s == 4 || s == 12) hit (1, s, 120);
                    if (s % 2 == 0) hit (3, s, 75);
                    if (s == 14 && rnd.nextFloat() < 0.5f) hit (1, s, 60);
                    break;
                case 4:                   /* hip hop */
                    if (s == 0 || s == 7 || (s == 10 && fills) || s == 11) hit (0, s, s == 0 ? 115 : 95);
                    if (s % 8 == 4) hit (1, s, 115);
                    if (s % 2 == 0) hit (3, s, s % 4 == 0 ? 85 : 65);
                    break;
                case 5:                   /* trap */
                    if (s == 0 || s == 3 || s == 10 || (s == 14 && fills)) hit (0, s, 115);
                    if (s == 8) hit (1, s, 120);
                    hit (3, s, s % 4 == 0 ? 90 : 60 + rnd.nextInt (25));
                    break;
            }
        }
        say ("IDEA - " + String (G.name).toUpperCase() + " DRUMS: " + G.why + " (" + String (G.bpmLo) + "-" + String (G.bpmHi) + " BPM). AGAIN: another one");
        changed();
        return rack->getName();
    }

    /* bass, chords and melody: onto the selected instrument track (your synth plays it), else a new track with the built-in synth */
    const char* partName = part == Part::bass ? "BASS" : part == Part::chords ? "CHORDS" : "MELODY";
    auto* t = dynamic_cast<te::AudioTrack*> (te::findTrackForID (*edit, selTrack));
    bool own = t != nullptr && ! isRack (*t) && isInstrumentTrack (*t);
    if (own && ! isHardware (*t))   /* your own synth only: a built-in 4AM track (another idea) gets a new track */
    {
        own = false;
        for (auto* p : t->pluginList) if (p->isSynth() && dynamic_cast<te::FourOscPlugin*> (p) == nullptr && dynamic_cast<FourAmPlugin*> (p) == nullptr) own = true;
    }
    double at = start;
    if (own)
        for (auto* cl : t->getClips())   /* no clip on top of yours: after the last one that is in the way */
        {
            const double a = edit->tempoSequence.toBeats (cl->getPosition().getStart()).inBeats(), b = edit->tempoSequence.toBeats (cl->getPosition().getEnd()).inBeats();
            if (a < at + 16.0 && b > at) at = std::ceil (b / 4.0 - 1.0e-6) * 4.0;
        }
    if (! own)
    {
        t = addTrack (nullptr);
        if (t == nullptr) return {};
        t->setName (String (G.name).toUpperCase() + " " + partName);
    }
    auto* c = addClip (*t, te::BeatPosition::fromBeats (at), te::BeatDuration::fromBeats (16));
    if (c == nullptr) return {};
    c->setName (String (G.name) + " " + String (partName).toLowerCase());
    if (own) ideaClip = c->itemID;
    auto& seq = c->getSequence();
    auto* um = &edit->getUndoManager();
    auto add = [&] (int note, double b, double len, int vel) { seq.addNote (jlimit (0, 127, note), te::BeatPosition::fromBeats (b), te::BeatDuration::fromBeats (len), vel, 0, um); };

    for (int bar = 0; bar < 4; ++bar)
    {
        const double b0 = bar * 4.0;
        const int root = rootAt (at + b0);
        const bool minor = minorAt (at + b0);
        if (part == Part::bass)
        {
            const int low = 36 + root;   /* C2 + root */
            switch (gi)
            {
                case 0: case 7:                      /* house / edm: off-beat bass */
                    for (int q = 0; q < 4; ++q) add (low + (rnd.nextFloat() < 0.15f ? 12 : 0), b0 + q + 0.5, 0.4, 100);
                    break;
                case 1: case 6:                      /* techno / trance: rolling 16ths, skip the kick */
                    for (int s = 0; s < 16; ++s) if (s % 4 != 0) add (low + (s % 4 == 3 && rnd.nextFloat() < 0.3f ? 12 : 0), b0 + s * 0.25, 0.2, s % 2 ? 90 : 105);
                    break;
                case 2:                              /* synthwave: driving 8ths */
                    for (int e = 0; e < 8; ++e) add (low + (e % 2 && rnd.nextFloat() < 0.4f ? 12 : 0), b0 + e * 0.5, 0.42, e % 2 ? 85 : 105);
                    break;
                case 3:                              /* dnb: long notes with a slide-like octave */
                    add (low, b0, 1.5, 110); add (low + (variation % 2 ? 7 : 12), b0 + 2.5, 1.0, 95);
                    break;
                case 4:                              /* hip hop: root, a pickup */
                    add (low, b0, 1.2, 105); add (low + (minor ? 3 : 4), b0 + 2.75, 0.5, 85); add (low, b0 + 3.5, 0.4, 90);
                    break;
                case 5:                              /* trap 808: long, a fall to the fifth */
                    add (low, b0, 2.5, 115); if (rnd.nextFloat() < 0.6f) add (low + 7, b0 + 3.0, 0.75, 95);
                    break;
            }
        }
        else if (part == Part::chords)
        {
            const int base = 57 + root;   /* around A3 */
            const int third = minor ? 3 : 4;
            Array<int> tones { 0, third, 7, (gi == 0 || gi == 4) ? (minor ? 10 : 11) : 12 };
            auto voiced = [&] (int i) { int n = base + tones[i]; while (n > 72) n -= 12; return n; };
            if (gi == 0 || gi == 7)        for (int q = 0; q < 4; ++q) for (int i = 0; i < 4; ++i) add (voiced (i), b0 + q + (gi == 0 ? 0.5 : 0.0), 0.35, 95);   /* stabs */
            else if (gi == 1)              for (int i = 0; i < 3; ++i) add (voiced (i), b0 + 0.75, 0.25, 90);                                                  /* one dub stab */
            else                           for (int i = 0; i < 4; ++i) add (voiced (i), b0, 3.9, 85);                                                         /* pads */
        }
        else
        {
            /* melody: chord tones in a rhythm of the genre, a step out of the chord now and then */
            const int base = 69 + root;
            const int scale[] = { 0, minor ? 3 : 4, 7, 12, minor ? 10 : 11, 5 };
            const double step = (gi == 1 || gi == 6 || gi == 3) ? 0.25 : 0.5;
            for (double x = 0; x < 4.0; x += step)
            {
                if (rnd.nextFloat() < (gi == 6 ? 0.15f : 0.35f)) continue;
                int n = base + scale[rnd.nextInt (rnd.nextFloat() < 0.8f ? 4 : 6)];
                while (n > 84) n -= 12;
                add (n, b0 + x, step * 0.9, 80 + rnd.nextInt (30));
            }
        }
    }
    selectTrack (t);
    selectOnly (c);
    selectClip (c);
    const String why = part == Part::bass ? (gi == 0 || gi == 7 ? "the bass sits between the kicks (off-beat)" : gi == 1 || gi == 6 ? "rolling 16ths that leave the kick alone" : gi == 2 ? "driving 8ths on the root with octave jumps" : gi == 3 ? "long notes, the drums carry the speed" : gi == 4 ? "root notes with a pickup" : "a long 808 with a fall")
                   : part == Part::chords ? (gi == 0 || gi == 7 ? "short stabs on the beat" : gi == 1 ? "one dub stab per bar" : "long pads that hold the bar")
                                    : "chord tones in the genre's rhythm, now and then a step outside";
    say ("IDEA - " + String (G.name).toUpperCase() + " " + partName + ": " + why + (chords().isEmpty() ? " (A minor - add chords to the chord lane and it follows them)" : " (follows your chord lane)") + ". AGAIN: another one");
    changed();
    return t->getName();
}
