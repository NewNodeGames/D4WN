/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
/* What D4WN knows about the SWTD instruments: what each one is great at. She suggests one when a track
   gets a name like "bass" or "pad", when a new track still has the plain 4OSC on it, or now and then
   to fit the music you told her about. Only installed ones get a LOAD IT button; the others: P0RT4L. */
#pragma once

namespace synthtips
{
    struct Tip
    {
        const char* key;     /* matched against the plugin's name (upper case, letters and digits only) */
        const char* shown;   /* how she writes it */
        const char* roles;   /* bass pad lead keys brass arp pluck strings drone drums weird */
        const char* genres;  /* techno hiphop weird */
        const char* line;
    };

    static const Tip tips[] = {
        { "KONSEQUENT", "KONSEQUENT 73", "bass lead", "techno hiphop", "For a bass that pushes air: KONSEQUENT 73. Two oscillators into that ladder filter and you're done." },
        { "PROBLEM6", "PROBLEM 6", "pad arp keys", "weird", "Want that Stranger Things glow? PROBLEM 6 - slow attack, a touch of chorus, an arp on top." },
        { "PROBLEM12", "PROBLEM 12", "pad keys weird", "weird", "PROBLEM 12 makes pads that move by themselves. Stack the oscillators and let them drift." },
        { "REEVES", "REEVES", "pad keys strings", "hiphop", "REEVES gives you warm 80s poly pads. Lots of voices, lots of room to breathe." },
        { "TREEGONE", "TREEGONE", "pad lead brass", "techno", "TREEGONE for big, dark poly sounds - three oscillators per voice get huge fast." },
        { "F1VE", "F1VE", "keys pad pluck", "hiphop", "Quick chords? F1VE. Warm, direct, no fuss - perfect for keys." },
        { "DR34MLESS", "DR34MLESS", "pad strings brass", "weird", "Blade Runner vibes: DR34MLESS. Slow brass, a little ring mod, let it breathe." },
        { "OBERB", "OBERB\xc3\x9c" "RGERMEISTER", "brass pad lead", "techno hiphop", "Brass stabs that jump out of the speakers? OBERB\xc3\x9c" "RGERMEISTER." },
        { "YR1998", "YR-1998", "lead pad arp", "techno", "Trance supersaws and 90s leads: YR-1998. Turn up the detune and grin." },
        { "MATRATZE", "MATRATZE", "bass pad weird drone", "weird techno", "MATRATZE: four voices and a patchbay - paraphonic basses and the strange stuff." },
        { "HARTERMIST", "HARTERMIST", "pad drone", "weird techno", "HARTERMIST for wide stereo pads and atmospheres - analog, with effects that make it float." },
        { "OASE", "OASE", "pad strings keys", "weird", "OASE does huge, lush pads - 90s luxury, sixteen voices of it." },
        { "PIPAPO", "PIPAPO", "pluck pad lead", "techno", "PIPAPO for shiny modern plucks and wide pads." },
        { "DURST", "DURST", "pad lead weird", "weird techno", "DURST for sounds that change while you hold the key. Modulation everywhere." },
        { "JEIN", "JEIN", "pad keys strings", "hiphop weird", "JEIN: 90s digital pads and bells, that crystal shimmer." },
        { "HERRIN", "HERRIN", "pad lead bass weird", "techno weird", "HERRIN is two synths that play off each other - layer them, split them, drive them into dirt." },
        { "SCH1T", "SCH1T", "pad arp", "techno", "SCH1T has a trance gate - chop your pads into rhythm in seconds." },
        { "SDPOL", "S\xc3\x9c" "DPOL 1A", "lead pluck pad", "techno", "S\xc3\x9c" "DPOL 1A for clean, modern leads and plucks. Fast and easy." },
        { "SUEDPOL", "S\xc3\x9c" "DPOL 1A", "lead pluck pad", "techno", "S\xc3\x9c" "DPOL 1A for clean, modern leads and plucks. Fast and easy." },
        { "SUPERLOVA", "SUPERLOVA", "pad lead", "techno", "SUPERLOVA for glassy 90s rave pads with that shine." },
        { "SUPERGEMEIN", "SUPER GEMEIN", "pad brass strings", "weird", "SUPER GEMEIN: two layers in the spirit of the CS-80 - huge pads and brass that move." },
        { "CRUISE", "CRUISE", "pad keys", "hiphop", "CRUISE: chord memory and warm pads. Very cinematic." },
        { "KIRRE", "KIRRE", "pad lead", "techno", "KIRRE for big modern wavetable pads." },
        { "UNFASSBAR", "UNFASSBAR M", "pad weird", "weird", "UNFASSBAR M for wavetable textures - gritty, digital, alive." },
        { "SCHULTZ", "SCHULTZ", "bass lead", "techno", "SCHULTZ for mono basses with bite. Techno loves it." },
        { "FIKH", "FIKH-ST", "drone bass weird", "weird techno", "FIKH-ST for dark drones, heavy basses and textures that crush." },
        { "BA55", "BA-55", "bass", "techno", "Acid and rave basslines? BA-55 - gritty, aggressive, and it even does kicks." },
        { "DOPPELKOPF", "DOPPELKOPF", "bass arp weird", "weird techno", "DOPPELKOPF is four mono synths in one - great for bass and arps that lock into each other." },
        { "HOLYMOLY", "HOLYMOLY", "pad weird drone", "weird", "HOLYMOLY for evolving monsters - half analog, half digital." },
        { "HOLZWEG", "HOLZWEG", "arp weird", "weird", "HOLZWEG writes melodies by itself. Patch a cable and let it wander." },
        { "UBOOT", "U-BOOT", "bass arp weird", "weird techno", "U-BOOT for deep subharmonic bass and polyrhythms." },
        { "SAUNA", "SAUNA", "weird pluck", "weird", "SAUNA for pipes, breath and metal - sounds no oscillator makes." },
        { "DROHNE", "DROHNE", "drone weird", "weird", "DROHNE grows drones under everything. Hold one note and wait." },
        { "SOLARIUM", "SOLARIUM-23A", "drone pad", "weird", "SOLARIUM-23A for long, glowing drones and ambient beds." },
        { "GELENKBUSFAHRER", "GELENKBUSFAHRER", "bass lead arp", "techno hiphop", "GELENKBUSFAHRER: that classic little 80s mono - bouncy basslines, sequences, bright leads." },
        { "HERZRASEN", "HERZRASEN", "drums", "techno", "Drums that hit like a club: HERZRASEN." },
        { "DRUMFRUIT", "DRUMFRUIT INSECT", "drums", "techno hiphop", "DRUMFRUIT INSECT for raw, dirty drums." },
        { "T000R", "T000R!", "drums", "techno hiphop", "T000R! for classic drum machine beats - the kind every genre grew up on." },
        { "HEXENKESSEL", "HEXENKESSEL", "drums weird", "weird techno", "HEXENKESSEL for metallic, odd drums." },
        { "FRANZB", "MF FRANZB\xc3\x84" "R", "drums", "techno", "MF FRANZB\xc3\x84" "R for punchy analog drums." },
        { "HD0815", "HD-0815", "drums weird", "weird techno", "HD-0815 for wild synthesized percussion." },
        { "PILSNER", "PILSNER-23", "drums weird", "weird", "PILSNER-23 for drums from a modular world." },
        { "COLLAPSE", "COLLAPSE", "drums weird", "weird", "COLLAPSE builds drums out of physics - things fall, bounce and break." },
        { "DAMPF", "DAMPF", "drums weird", "weird", "DAMPF for percussion that wobbles and grinds." },
        { "DAUERWELLE", "DAUERWELLE", "drums", "hiphop", "DAUERWELLE for synthwave drums - big snares, gated reverb, very 80s." },
    };

    /* the role a track name hints at, or empty */
    inline String roleOf (const String& name)
    {
        auto n = name.toLowerCase();
        if (n.contains ("bass") || n.contains ("sub")) return "bass";
        if (n.contains ("pad")) return "pad";
        if (n.contains ("lead")) return "lead";
        if (n.contains ("key") || n.contains ("piano") || n.contains ("chord")) return "keys";
        if (n.contains ("brass")) return "brass";
        if (n.contains ("arp")) return "arp";
        if (n.contains ("pluck")) return "pluck";
        if (n.contains ("string")) return "strings";
        if (n.contains ("drone")) return "drone";
        if (n.contains ("drum") || n.contains ("perc") || n.contains ("kick")) return "drums";
        return {};
    }

    inline String squash (const String& s)
    {
        String out;
        for (auto c : s.toUpperCase()) if (CharacterFunctions::isLetterOrDigit (c) && c < 128) out << String::charToString (c);
        return out;
    }
}
