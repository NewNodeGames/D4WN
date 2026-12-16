// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/PumpDsp.h"
#include <cstdio>
#include <vector>

static int fails = 0;
#define CHECK(c, m) do { if (! (c)) { std::printf ("FAIL: %s\n", m); ++fails; } } while (0)

int main()
{
    for (int s = 0; s < PumpDsp::numShapes; ++s)
    {
        CHECK (PumpDsp::duck (0.0f, s) > 0.95f, "down on the beat");
        CHECK (PumpDsp::duck (0.99f, s) < 0.02f, "back up before the next beat");
    }
    /* 120 bpm, 1/4: one beat = 0.5 s */
    PumpDsp d; d.prepare (48000);
    const int n = 48000;
    std::vector<float> a (n, 1.0f), b (n, 1.0f);
    float* ch[2] = { a.data(), b.data() };
    d.process (ch, 2, n, 0.0, 120.0 / 60.0 / 48000.0, 0.8f, 2, 0);
    CHECK (a[480] < 0.4f, "ducked 10 ms after the beat");
    CHECK (a[23000] > 0.95f, "open just before the next beat");
    CHECK (a[24480] < 0.4f, "ducked again on beat 2");
    bool finite = true; float minv = 2;
    for (float v : a) { finite = finite && std::isfinite (v); minv = std::min (minv, v); }
    CHECK (finite && minv >= 0.19f, "never below 1 - depth");
    /* no click: the gain moves smoothly */
    float jump = 0; for (int i = 1; i < n; ++i) jump = std::max (jump, std::abs (a[i] - a[i - 1]));
    CHECK (jump < 0.02f, "no click");
    /* DUCK TO KICK: kicks on beat 0 and 2 of a 4-beat pattern starting at beat 1, the clip ends at beat 9 */
    {
        PumpDsp k; k.prepare (48000);
        const int m = 48000 * 6;                       /* 12 beats at 120 bpm */
        std::vector<float> x (m, 1.0f), y (m, 1.0f);
        float* c2[2] = { x.data(), y.data() };
        const double offs[2] = { 0.0, 2.0 };
        k.processHits (c2, 2, m, 0.0, 120.0 / 60.0 / 48000.0, 0.8f, 2, 0, offs, 2, 1.0, 9.0, 4.0);
        auto at = [&] (double beat) { return x[(size_t) (beat * 24000.0)]; };
        CHECK (at (0.5) > 0.98f, "full before the beat starts");
        CHECK (at (1.02) < 0.4f, "down on the first kick");
        CHECK (at (2.5) > 0.95f, "back up between the kicks");
        CHECK (at (3.02) < 0.4f, "down on the second kick");
        CHECK (at (4.5) > 0.95f, "no kick on beat 3.5 of the pattern: full");
        CHECK (at (5.02) < 0.4f, "the pattern repeats");
        CHECK (at (9.02) > 0.98f, "the beat clip is over: no more ducking");
        k.processHits (c2, 2, 4800, 0.0, 120.0 / 60.0 / 48000.0, 0.8f, 2, 0, nullptr, 0, 0, 0, 0);
        CHECK (x[4799] > 0.98f, "stopped: full");
    }
    if (fails == 0) std::printf ("pump: all good\n");
    return fails;
}
