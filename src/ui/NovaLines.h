/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
/* What the hologram says. Warm, dry, a friend in the studio who believes in you - never cheesy, never needy. */
#pragma once

namespace nova
{
    /* app start, by time of day */
    inline const char* morning[] = {
        "Morning. Coffee first, then we make something loud.",
        "Early session. The best ideas show up before the inbox does.",
        "Good morning. Fresh ears today - use them.",
        "You're up early. I like where this is going.",
    };
    inline const char* day[] = {
        "Hey. Ready when you are.",
        "Back at it. Let's find a sound nobody has.",
        "Hey you. What are we building today?",
        "Good to see you. Load something and press play.",
        "There you are. I kept your seat warm.",
    };
    inline const char* evening[] = {
        "Evening session. The good ones always start like this.",
        "Lights low, levels up. Let's go.",
        "Long day? Let the music do the talking.",
        "Hey. Leave the day outside - it's just us and the loop now.",
    };
    inline const char* night[] = {
        "Late night again. My favourite kind of session.",
        "Everyone's asleep. Perfect time to be loud on headphones.",
        "Night mode. This is where the weird ideas live.",
        "2am energy. Don't judge it yet - just record it.",
    };

    /* it plays and it sounds good */
    inline const char* praiseDrums[] = {
        "Those drums slap.",
        "That groove is dangerous. Keep it.",
        "The hats are doing something special right now.",
        "Okay, that kick hits right in the chest.",
        "This beat walks like it owns the room.",
        "I can't sit still to this. That's a good sign.",
        "The swing on this is exactly right.",
        "Loop it once more - I want to hear that fill again.",
        "Drums like that make the rest easy.",
        "That snare cracks. Nice.",
    };
    inline const char* praiseBass[] = {
        "That bass is huge.",
        "That bassline has a pulse. Love it.",
        "Low end like that makes the whole floor move.",
        "Bass and kick are finally talking to each other.",
        "That's a bass you feel before you hear it.",
        "Okay, that bass is rude. In the best way.",
        "That synth sounds expensive. It isn't. That's the trick.",
        "This sound has a face. Don't lose it.",
    };
    inline const char* praiseGeneral[] = {
        "This is starting to sound like you.",
        "You're onto something. Don't overthink it.",
        "That part right there - that's the hook.",
        "I've heard this loop twenty times and I'm not tired of it.",
        "Honestly? That's a vibe.",
        "This would sound insane in a dark club.",
        "You made that out of nothing. Think about that for a second.",
        "Whatever you just did - do more of it.",
        "Your ears are on point today.",
        "This is the part people will remember.",
        "It's getting better every pass. I can hear it.",
        "Trust the loop. It's telling you where to go.",
    };

    /* mixing tips */
    inline const char* tipMud[] = {
        "Cut a little around 250 Hz and the kick will breathe.",
        "It's getting muddy down low. Try a gentle cut around 300 Hz on the pads.",
        "Too many things live at 200-400 Hz. Pick a winner, cut the rest.",
        "Bass and kick fight a bit. Duck the bass with PUMP - one click.",
    };
    inline const char* tipHarsh[] = {
        "The top is a bit sharp. A small cut around 3-5 kHz on the loudest synth?",
        "Ears getting tired? Pull 2 dB out near 4 kHz and listen again.",
    };
    inline const char* tipThin[] = {
        "Feels a little thin. A low shelf on the bass, or a sub one octave down?",
        "Where's the weight? Try the bass an octave lower for 4 bars.",
    };
    inline const char* tipLoud[] = {
        "It's hitting the ceiling. Pull the master down a bit - loud isn't better, it's just loud.",
        "The red lights are on. Turn the busiest track down 3 dB and see if you miss anything.",
    };
    inline const char* tipGeneral[] = {
        "Try muting one thing. If you don't miss it, it can go.",
        "Before you add another sound - turn something down instead.",
        "Pan the hats a little left. Small move, big space.",
        "Reverb on everything sounds far away. Put it on one thing and let the rest stay close.",
        "Listen quieter. If it still slaps at low volume, it's good.",
        "Give the snare its own room: a short reverb, a sharp cut below 150 Hz.",
        "Bounce it and walk away for five minutes. Your ears will thank you.",
        "A/B with a song you love. The MIX room has REFERENCE for that.",
        "Try a SEND instead of an insert reverb. Cleaner, and it glues the tracks.",
        "Automate one thing over 8 bars. Movement keeps people listening.",
        "Drop the drums for two bars before the big part. The return will hit twice as hard.",
        "Velocity on the hats - not every hit needs to be the same.",
        "If the melody fights the vocal space, move it up an octave.",
        "Sidechain the pad to the kick. Instant pump, instant space.",
        "Short decay on the bass, longer on the kick. They'll stop stepping on each other.",
        "Check it in mono once. If something disappears, it's a phase thing.",
        "Less is a lot. Strip it back and see what's really carrying the song.",
        "A filter sweep on the last bar of a section is a cheap trick that always works.",
        "Duplicate the loop and change one thing every 8 bars. That's arrangement.",
        "Name your tracks. Future you will be grateful at 3am.",
        "Save a version before you try something wild. Ctrl+S, then go crazy.",
        "Try IDEA for a counter-melody. Even a bad one shows you the right one.",
        "When it's done, it's done. Export it and start the next one.",
    };

    /* things that just happened */
    inline const char* newTrack[] = {
        "New track. Fresh canvas.",
        "Another layer. Make it earn its place.",
        "Ooh, what are we adding?",
        "More sounds - I'm listening.",
    };
    inline const char* tookTake[] = {
        "Got it. That take had feel.",
        "Recorded. Don't fix it too much - the mistakes are the human part.",
        "Nice take. Want to keep that one?",
        "That's a keeper. Or try one more - you're warmed up now.",
        "Captured. You played that like you meant it.",
    };
    inline const char* longLoop[] = {
        "You've been in this loop a while. That means it's good.",
        "Still on this loop? Time to build the next 8 bars around it.",
        "I could listen to this all night. But the song needs a chorus.",
        "This loop is ready. Drag it out and make it a song.",
    };
    inline const char* idle[] = {
        "Still here. Take your time.",
        "Stuck? Mute everything but the drums and start over from there.",
        "Silence is part of the process. But so is pressing play.",
        "No pressure. Good songs take breaks too.",
        "Thinking? I'll be right here.",
        "Try something stupid. Sometimes that's the one.",
    };
    inline const char* exported[] = {
        "Exported. You finished something. Most people don't.",
        "It's out of the box. Go play it in the car.",
    };

    /* getting to know you: a question and the answers to tap */
    struct Question { const char* key; const char* text; const char* answers[3]; const char* replies[3]; };
    inline const Question questions[] = {
        { "genre", "What are we making today?", { "Techno", "Hip-hop", "Something weird" },
          { "Dark room, strobes. Got it.", "Boom bap or trap? Either way - let it knock.", "My favourite answer. No rules then." } },
        { "why", "Quick question - what got you into making music?", { "A song", "Hardware", "Just curious" },
          { "One song can do that. Make the next one for someone else.", "Knobs and cables. I knew it.", "Curious is the best start there is." } },
        { "ears", "Headphones or speakers today?", { "Headphones", "Speakers", "Both" },
          { "Then check the low end on speakers later. Trust me.", "Nice. Keep the volume sane and your ears will last.", "Smart. That's how mixes travel." } },
        { "mood", "How's your head today?", { "Good", "Tired", "All over the place" },
          { "Then let's make something loud.", "Then we keep it simple. One loop, one idea.", "Same. Let's put it in a song." } },
        { "goal", "What's the plan for this one?", { "Finish it", "Just jam", "Learn something" },
          { "Then no new sounds - only arrangement from here.", "Best kind of session. Nothing to prove.", "Pick one thing - EQ, groove, or sound design. I'll keep tips coming." } },
        { "time", "How long have you been making beats?", { "Just started", "A few years", "Forever" },
          { "Then you're doing great. Seriously.", "You can hear it. The choices are getting confident.", "Then teach me something." } },
        { "late", "Do you work better late at night or early?", { "Night", "Morning", "Whenever" },
          { "Night owl. I'll keep the lights low.", "Morning ears are the honest ones.", "Inspiration doesn't check the clock." } },
        { "gear", "Got a favourite synth?", { "One of these", "Hardware one", "Still looking" },
          { "Good taste.", "Plug it in sometime. I want to hear it.", "Try a few in the browser. One will talk to you." } },
    };
}
