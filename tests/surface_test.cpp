// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/Surface.h"
#include <cstdio>
static int fails = 0;
#define CHECK(c, m) do { if (! (c)) { std::printf ("FAIL: %s\n", m); ++fails; } } while (0)
int main()
{
    auto& s = surface::Shared::get();
    CHECK (s.pad (5, 10, 36) == -1, "off: nothing caught");
    s.active = true; s.source[0] = 5; s.source[1] = 6;
    /* Launchkey MK4 layout */
    int n = 0; auto* p = surface::profiles (n);
    s.knobCh = p[0].knobCh; s.padCh = p[0].padCh; s.learning = false;
    for (int i = 0; i < 8; ++i) s.knobCC[(size_t) i] = p[0].knobCC[i];
    for (int i = 0; i < 16; ++i) s.padNote[(size_t) i] = p[0].padNotes[i];
    s.padTarget[0] = 60; s.padTarget[3] = 42;
    CHECK (s.pad (5, 10, 36) == 60, "pad 1 plays the first voice");
    CHECK (s.pad (6, 10, 39) == 42, "pad 4 from the DAW port");
    CHECK (s.lastPad.load() == 3, "last pad remembered");
    CHECK (s.pad (9, 10, 36) == -1, "another keyboard (an MPE one) stays untouched");
    CHECK (s.pad (5, 1, 36) == -1, "keys on channel 1 are keys");
    /* default: the knobs go on to the plugin (its own MIDI learn sees them) */
    CHECK (! s.knob (6, 16, 23, 77) && s.knobValue[2].load() != 77, "knob passes to the plugin by default");
    s.taught[2] = true;
    CHECK (s.knob (6, 16, 23, 66) && s.knobValue[2].load() == 66, "a knob taught with LEARN stays with D4WN");
    s.taught[2] = false;
    s.grabKnobs = true;
    CHECK (s.knob (6, 16, 23, 55) && s.knobValue[2].load() == 55, "LEARN running: D4WN takes the knob");
    s.grabKnobs = false;
    s.autoWrite = true;
    CHECK (! s.knob (6, 16, 23, 44), "AUTO on: a knob nobody taught still goes to the plugin - nothing is mapped by itself");
    s.taught[2] = true;
    CHECK (s.knob (6, 16, 23, 45) && s.knobValue[2].load() == 45, "AUTO on: a taught knob goes through D4WN and is written");
    s.taught[2] = false;
    s.autoWrite = false;
    s.passKnobs = false;   /* D4WN picks (the old way) */
    CHECK (s.knob (6, 16, 23, 100) && s.knobValue[2].load() == 100, "encoder 3");
    s.knobCh = 16;
    CHECK (! s.knob (6, 1, 23, 100), "wrong channel when a channel is set");
    s.knobCh = 0;
    CHECK (s.knob (6, 1, 23, 90) && s.knobValue[2].load() == 90, "any channel (Launchkey standalone)");
    s.transportCCs = true;
    CHECK (s.knob (6, 16, 115, 127) && s.transport.exchange (0) == 1, "PLAY");
    CHECK (s.knob (6, 16, 117, 127) && s.transport.exchange (0) == 3, "REC");
    CHECK (s.knob (6, 16, 116, 0) && s.transport.load() == 0, "button up does nothing");
    const uint8_t stop[] = { 0xf0, 0x7f, 0x7f, 0x06, 0x01, 0xf7 };
    CHECK (s.mmc (5, stop, 6) && s.transport.exchange (0) == 2, "MMC stop");
    s.transportCCs = false;
    s.learnTransport = 1;
    CHECK (s.knob (5, 1, 20, 127) && s.learnedTransport.exchange (0) == 1, "PLAY taught");
    CHECK (s.knob (5, 1, 20, 127) && s.transport.exchange (0) == 1, "the taught button plays");
    /* an unknown controller learns */
    s.knobCh = 0; s.padCh = 10; for (auto& k : s.knobCC) k = -1; for (auto& q : s.padNote) q = -1; s.learning = true;
    CHECK (s.knob (5, 1, 74, 10) && s.learnCC.load() == 74, "an unknown knob is offered to learn");
    CHECK (! s.knob (5, 1, 1, 10), "the mod wheel is never a knob");
    CHECK (! s.knob (5, 3, 20, 10), "MPE member channels are never learned");
    s.padTarget[2] = 50;
    CHECK (s.pad (5, 10, 38) == 50, "unknown pads: channel 10 from C1");
    CHECK (surface::looksLikeController ("launchkey mk4 61 midi") && ! surface::looksLikeController ("osmose"), "names");
    CHECK (surface::nameMatches ("launchkey mini mk4 37 midi", "launchkey*mk4"), "Launchkey Mini MK4 is a Launchkey MK4");
    CHECK (surface::nameMatches ("midiin2 (launchkey mini mk4 37", "launchkey*mk4"), "its DAW port too");
    CHECK (! surface::nameMatches ("launchkey mk3 49", "launchkey*mk4"), "not an MK3");
    CHECK (surface::isVirtualPort ("akai network - midi"), "a network port is no controller");
    if (fails == 0) std::printf ("surface: all good\n");
    return fails;
}
