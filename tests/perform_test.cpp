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
        double ph = 0, diff = 0, peak = 0, dryD2 = 0, edgeD2 = 0;
        long t = 0;
        float y1 = 0, y2 = 0, d1 = 0, d2 = 0;
        int blk = 0, edge = -1;
        auto block = [&] (bool held) {
            p.held[fx] = held;
            for (int i = 0; i < 512; ++i, ++t)
            {
                const double tp = std::fmod ((double) t / sr, 0.25), env = std::min (1.0, tp / 0.003) * std::exp (-tp / 0.08);
                l[(size_t) i] = r[(size_t) i] = 0.3f * (float) std::sin (ph) + (float) (0.4 * env * std::sin (2 * 3.14159265 * (660 + 110 * ((t / (long) (sr / 4)) % 5)) * tp));
                ph += 2 * 3.14159265 * 220 / sr;
            }
            std::vector<float> dry = l;
            float* ch[2] = { l.data(), r.data() };
            p.process (ch, 2, 512);
            for (int i = 0; i < 512; ++i)
            {
                dryD2 = std::max (dryD2, (double) std::abs (dry[(size_t) i] - 2 * d1 + d2)); d2 = d1; d1 = dry[(size_t) i];
                if (edge >= 0 && blk - edge < 3 && fx != PerformFx::crush && fx != PerformFx::riser) edgeD2 = std::max (edgeD2, (double) std::abs (l[(size_t) i] - 2 * y1 + y2));
                y2 = y1; y1 = l[(size_t) i];
                CHECK (std::isfinite (l[(size_t) i]) && std::isfinite (r[(size_t) i]), "finite");
                peak = std::max (peak, (double) std::abs (l[(size_t) i]));
                if (held) diff += std::abs (l[(size_t) i] - dry[(size_t) i]);
            }
            ++blk;
        };
        for (int b = 0; b < 200; ++b) block (false);
        edge = blk;
        for (int b = 0; b < 200; ++b) block (true);          /* ~2 s held */
        edge = blk;
        if (diff <= 10.0) std::printf ("fx %d: no change %.2f\n", fx, diff);
        CHECK (diff > 10.0, "it changes the sound while held");
        CHECK (peak < 2.5, "not too loud");
        diff = 0;
        for (int b = 0; b < 3; ++b) block (false);
        edge = -1;
        if (edgeD2 > dryD2 * 3 + 0.002) std::printf ("fx %d: click %.4f (dry %.4f)\n", fx, edgeD2, dryD2);
        CHECK (edgeD2 <= dryD2 * 3 + 0.002, "no click on press or release");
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
    /* every setting at its ends: still finite and not too loud */
    for (int fx = 0; fx < PerformFx::numFx; ++fx)
        for (int combo = 0; combo < 4; ++combo)
        {
            PerformFx::setting (fx, 0) = (float) (combo & 1); PerformFx::setting (fx, 1) = (float) (combo >> 1);
            PerformFx p; p.prepare (sr); p.bpm = 128;
            std::vector<float> l (512), r (512);
            double peak = 0; long t = 0; bool fin = true;
            for (int b = 0; b < 300; ++b)
            {
                p.held[fx] = b >= 50 && b < 250;
                for (int i = 0; i < 512; ++i, ++t)
                {
                    const double tp = std::fmod ((double) t / sr, 0.25), env = std::exp (-tp / 0.05);
                    l[(size_t) i] = r[(size_t) i] = (float) (0.5 * env * std::sin (2 * 3.14159265 * 110 * tp) + 0.2 * std::sin (t * 0.03));
                }
                float* ch[2] = { l.data(), r.data() };
                p.process (ch, 2, 512);
                for (int i = 0; i < 512; ++i) { fin = fin && std::isfinite (l[(size_t) i]); peak = std::max (peak, (double) std::abs (l[(size_t) i])); }
            }
            if (! fin || peak > 3.0) std::printf ("fx %d settings %d: peak %.2f\n", fx, combo, peak);
            CHECK (fin && peak < 3.0, "settings at their ends stay sane");
            PerformFx::setting (fx, 0) = PerformFx::defaultSetting (fx, 0); PerformFx::setting (fx, 1) = PerformFx::defaultSetting (fx, 1);
        }
    std::printf (fails == 0 ? "perform: all good\n" : "perform: %d failed\n", fails);
    return fails == 0 ? 0 : 1;
}
