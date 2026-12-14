/* PERFORM pads without the engine: every effect does something, stays finite and quiet enough, and lets go */
#include "../src/PerformFx.h"
#include <cstdio>
#include <vector>
#include <cmath>
static int fails = 0;
#define CHECK(c, msg) do { if (! (c)) { std::printf ("FAIL: %s\n", msg); ++fails; } } while (0)

int main()
{
    const double sr = 48000;
    for (int fx = 0; fx < PerformFx::numFx; ++fx)
    {
        PerformFx p;
        p.prepare (sr);
        p.bpm = 120;
        std::vector<float> l (512), r (512);
        double ph = 0, diff = 0, peak = 0;
        auto block = [&] (bool held) {
            p.held[fx] = held;
            for (int i = 0; i < 512; ++i) { l[(size_t) i] = r[(size_t) i] = 0.5f * (float) std::sin (ph); ph += 2 * 3.14159265 * 220 / sr; }
            std::vector<float> dry = l;
            float* ch[2] = { l.data(), r.data() };
            p.process (ch, 2, 512);
            for (int i = 0; i < 512; ++i)
            {
                CHECK (std::isfinite (l[(size_t) i]) && std::isfinite (r[(size_t) i]), "finite");
                peak = std::max (peak, (double) std::abs (l[(size_t) i]));
                if (held) diff += std::abs (l[(size_t) i] - dry[(size_t) i]);
            }
        };
        for (int b = 0; b < 200; ++b) block (false);
        for (int b = 0; b < 200; ++b) block (true);          /* ~2 s held */
        CHECK (diff > 10.0, "it changes the sound while held");
        CHECK (peak < 2.5, "not too loud");
        diff = 0;
        for (int b = 0; b < 1200; ++b) block (false);        /* ~13 s later: dry again */
        std::vector<float> dry (512);
        for (int i = 0; i < 512; ++i) dry[(size_t) i] = 0.5f * (float) std::sin (ph + 2 * 3.14159265 * 220 / sr * i);
        float* ch[2] = { l.data(), r.data() };
        for (int i = 0; i < 512; ++i) l[(size_t) i] = r[(size_t) i] = dry[(size_t) i];
        p.process (ch, 2, 512);
        double rest = 0;
        for (int i = 0; i < 512; ++i) rest += std::abs (l[(size_t) i] - dry[(size_t) i]);
        if (rest > 1.0) std::printf ("fx %d: %.3f left after release\n", fx, rest);
        CHECK (rest < 1.0, "back to dry after letting go");
    }
    std::printf (fails == 0 ? "perform: all good\n" : "perform: %d failed\n", fails);
    return fails == 0 ? 0 : 1;
}
