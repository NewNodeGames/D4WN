/* 4AM without the engine: every oscillator engine through every filter plays, stays finite and sane, dies away after
   the release; knobs turned fast never click; and it is cheap enough to play eight voices. */
#include "../src/FourAmDsp.h"
#include <cstdio>
#include <chrono>
#include <vector>
static int fails = 0;
#define CHECK(c, msg) do { if (! (c)) { std::printf ("FAIL: %s\n", msg); ++fails; } } while (0)
using namespace fouram;

static void wav (const char* path, const std::vector<float>& l, const std::vector<float>& r, int sr)
{
    FILE* f = std::fopen (path, "wb"); if (! f) return;
    const int n = (int) l.size(), bytes = n * 4;
    auto w32 = [&] (int v) { std::fwrite (&v, 4, 1, f); }; auto w16 = [&] (short v) { std::fwrite (&v, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); w32 (36 + bytes); std::fwrite ("WAVEfmt ", 1, 8, f); w32 (16); w16 (1); w16 (2); w32 (sr); w32 (sr * 4); w16 (4); w16 (16);
    std::fwrite ("data", 1, 4, f); w32 (bytes);
    for (int i = 0; i < n; ++i) { short a = (short) (std::max (-1.0f, std::min (1.0f, l[i])) * 32767), b = (short) (std::max (-1.0f, std::min (1.0f, r[i])) * 32767); w16 (a); w16 (b); }
    std::fclose (f);
}

int main()
{
    const int sr = 48000, B = 256;
    std::vector<float> l (B), r (B), demoL, demoR;
    const bool demo = std::getenv ("FOURAM_DEMO") != nullptr;
    for (int ea = 0; ea < 3; ++ea)
        for (int fl = 0; fl < 4; ++fl)
        {
            Engine e; e.prepare (sr);
            e.par[OSCA] = (float) ea; e.par[FILTER] = (float) fl; e.par[RESO] = 0.5f;
            double peak = 0, tail = 0; bool fin = true;
            for (int b = 0; b < 600; ++b)
            {
                if (b == 5) for (int k : { 48, 55, 60, 63, 67 }) e.noteOn (k, 0.9f);
                if (b == 200) for (int k : { 48, 55, 60, 63, 67 }) e.noteOff (k);
                e.process (l.data(), r.data(), B);
                for (int i = 0; i < B; ++i)
                {
                    fin = fin && std::isfinite (l[i]) && std::isfinite (r[i]);
                    if (b < 300) peak = std::max (peak, (double) std::max (std::abs (l[i]), std::abs (r[i])));
                    if (b > 560) tail = std::max (tail, (double) std::abs (l[i]));
                    if (demo && b < 330) { demoL.push_back (l[i]); demoR.push_back (r[i]); }
                }
            }
            std::printf ("%-8s > %-8s peak %.2f tail %.4f\n", choiceName (OSCA, ea), choiceName (FILTER, fl), peak, tail);
            CHECK (fin, "finite");
            CHECK (peak > 0.05 && peak < 1.5, "a sane level");
            CHECK (tail < 0.01, "dies away after the release (hall included)");
        }
    /* knobs turned fast: every continuous knob between its ends on every block, against it standing still */
    for (int p = 0; p < NPAR; ++p)
    {
        if (info (p).choices > 0 || p == BTUNE || p == PMOSC || p == PMENV) continue;   /* switches jump; pitch moves are pitch */
        auto rough = [&] (bool move) {
            Engine e; e.prepare (sr); e.par[OSCA] = 0; e.par[OSCB] = 0; e.par[SHAPE] = 0.0f; e.par[DETUNE] = 0; e.par[MIX] = 0;
            e.par[CHORUS] = 0; e.par[HALL] = 0; e.par[DELAY] = 0; e.par[DRIVE] = 0;
            float y1 = 0, y2 = 0, worst = 0;
            e.noteOn (57, 1.0f);
            for (int b = 0; b < 300; ++b)
            {
                e.par[p] = move ? ((b & 1) ? info (p).hi : info (p).lo) : info (p).lo;
                e.process (l.data(), r.data(), B);
                for (int i = 0; i < B; ++i) { if (b > 40) worst = std::max (worst, std::abs (l[i] - 2 * y1 + y2)); y2 = y1; y1 = l[i]; }
            }
            return worst;
        };
        const float still = std::max (rough (false), 0.002f), moving = rough (true);
        if (moving > still * 4.0f + 0.01f) std::printf ("knob %s clicks: %.4f vs %.4f\n", info (p).name, moving, still);
        CHECK (moving <= still * 4.0f + 0.01f, "turning a knob fast does not click");
    }
    /* cost: eight supersaw voices through the ladder, with all FX */
    {
        Engine e; e.prepare (sr); e.par[OSCA] = 1; e.par[OSCB] = 1; e.par[DELAY] = 0.3f; e.par[HALL] = 0.4f; e.par[DRIVE] = 0.3f;
        for (int k = 0; k < 8; ++k) e.noteOn (48 + k * 3, 0.8f);
        const auto t0 = std::chrono::steady_clock::now();
        for (int b = 0; b < sr * 5 / B; ++b) e.process (l.data(), r.data(), B);
        const double s = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        std::printf ("8 supersaw voices + FX: %.1f %% of one core\n", s / 5.0 * 100.0);
        CHECK (s / 5.0 < 0.5, "cheap enough");
    }
    if (demo) wav (std::getenv ("FOURAM_DEMO"), demoL, demoR, sr);
    std::printf (fails ? "4am: %d failed\n" : "4am: all good\n", fails);
    return fails ? 1 : 0;
}
