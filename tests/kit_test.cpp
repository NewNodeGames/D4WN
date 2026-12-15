/* KitDsp: a pad plays, reverse plays the end first, choke cuts, gate releases, the slicer finds the hits of a loop */
#include "../src/KitDsp.h"
#include <cstdio>

static int fails = 0;
#define CHECK(c, msg) do { if (! (c)) { std::printf ("FAIL: %s\n", msg); ++fails; } } while (0)

static kit::SampleRef makeLoop (double sr, int hits, double seconds)
{
    auto s = std::make_shared<kit::Sample>();
    s->rate = sr;
    const int n = (int) (sr * seconds);
    s->buf.setSize (1, n);
    s->buf.clear();
    auto* d = s->buf.getWritePointer (0);
    for (int h = 0; h < hits; ++h)
    {
        const int at = n * h / hits;
        for (int i = 0; i < (int) (sr * 0.08) && at + i < n; ++i)
            d[at + i] = 0.8f * std::exp (-i / (float) (sr * 0.015)) * std::sin (i * 0.3f + (h % 3) * 0.7f) * (h % 2 ? 0.6f : 1.0f);
    }
    return s;
}

int main()
{
    const double sr = 48000;
    auto loop = makeLoop (sr, 8, 2.0);
    kit::Engine e;
    e.prepare (sr);
    e.numPads = 2;
    e.pads[0].smp = loop; e.pads[0].note = 36; e.pads[0].k[kit::END] = 0.125f;
    e.pads[1].smp = loop; e.pads[1].note = 37; e.pads[1].k[kit::START] = 0.125f; e.pads[1].k[kit::END] = 0.25f;
    std::vector<float> L (4096), R (4096);
    auto run = [&] { std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f); e.render (L.data(), R.data(), 4096, 120); float p = 0; for (float x : L) p = std::max (p, std::abs (x)); return p; };

    CHECK (e.padForNote (37) == 1, "pad for note");
    e.noteOn (0, 1.0f);
    CHECK (run() > 0.3f, "a pad plays");
    /* reverse: the first sample out is from the region's end (quiet tail), the loud hit comes last */
    e.prepare (sr);
    e.pads[0].reverse = true;
    e.noteOn (0, 1.0f);
    run();
    CHECK (std::abs (L[0]) < 0.05f, "reverse starts at the quiet end");
    e.pads[0].reverse = false;
    /* choke: pad 1 in group 1 cuts pad 0 in group 1 */
    e.prepare (sr);
    e.pads[0].choke = e.pads[1].choke = 1;
    e.pads[0].k[kit::END] = 1.0f;
    e.noteOn (0, 1.0f); run();
    e.noteOn (1, 1.0f); run(); run(); run();
    CHECK (e.activeVoices() <= 1, "choke cuts the other");
    /* gate: note off releases */
    e.prepare (sr);
    e.pads[0].choke = 0; e.pads[0].gate = true; e.pads[0].k[kit::RELEASE] = 0.0f;
    e.noteOn (0, 1.0f); run();
    e.noteOff (0); run(); run();
    CHECK (e.activeVoices() == 0, "gate releases on note off");
    /* filter and drive stay finite and bounded */
    e.prepare (sr);
    e.pads[0].gate = false; e.pads[0].filter = kit::F_LP; e.pads[0].k[kit::RESO] = 1.0f; e.pads[0].k[kit::DRIVE] = 1.0f; e.pads[0].k[kit::CUTOFF] = 0.3f;
    e.noteOn (0, 1.0f);
    float pk = run();
    CHECK (std::isfinite (pk) && pk < 4.0f, "filter + drive bounded");

    /* PITCH and PAN per step: +12 semitones plays twice as fast (the hit ends in half the time), pan right silences the left */
    {
        e.prepare (sr);
        e.pads[0].filter = kit::F_OFF; e.pads[0].k[kit::DRIVE] = 0.0f; e.pads[0].k[kit::RESO] = 0.0f;
        e.pads[0].k[kit::END] = 0.125f; e.pads[0].gate = false;
        auto playLen = [&] (float tune) { e.prepare (sr); e.noteOn (0, 1.0f, tune, 0.0f); int blocks = 0; while (e.activeVoices() > 0 && blocks < 200) { run(); ++blocks; } return blocks; };
        const int normal = playLen (0.0f), up = playLen (12.0f);
        std::printf ("pitch: %d blocks normal, %d an octave up\n", normal, up);
        CHECK (up < normal && up >= normal / 2 - 1, "PITCH per step: an octave up plays in half the time");
        e.prepare (sr);
        e.pads[0].k[kit::PAN] = 0.5f;
        e.noteOn (0, 1.0f, 0.0f, 0.5f);
        run();
        float l = 0, r = 0; for (int i = 0; i < 4096; ++i) { l = std::max (l, std::abs (L[(size_t) i])); r = std::max (r, std::abs (R[(size_t) i])); }
        CHECK (r > 0.1f && l < r * 0.05f, "PAN per step: all the way right");
    }

    /* the slicer: 8 hits in 2 s -> 8 slices; the tempo: 1 bar at 120 */
    auto ons = kit::onsets (loop->buf.getReadPointer (0), loop->buf.getNumSamples(), sr, 0.5f);
    std::printf ("onsets: %d\n", (int) ons.size());
    CHECK (ons.size() == 8, "8 hits found");
    for (size_t i = 0; i < ons.size(); ++i)
        CHECK (std::abs (ons[i] - (int) (i * loop->buf.getNumSamples() / 8)) < 600, "slice at its hit");
    int bars = 0;
    const double bpm = kit::guessBpm (2.0, &bars);
    CHECK (std::abs (bpm - 120) < 0.01 && bars == 1, "tempo of a 2 s loop: 1 bar at 120");
    CHECK (std::abs (kit::guessBpm (8.0) - 120) < 0.01, "tempo of an 8 s loop: 4 bars at 120");
    std::printf (fails == 0 ? "kit: all good\n" : "kit: %d failed\n", fails);
    return fails == 0 ? 0 : 1;
}
