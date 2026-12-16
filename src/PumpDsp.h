/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
/* PUMP: the sound ducks in time like a sidechained kick, without a kick. Pure C++ (tested in tests/pump_test.cpp). */
#pragma once
#include <cmath>
#include <algorithm>

struct PumpDsp
{
    static constexpr int numRates = 5, numShapes = 3;
    static const char* rateName (int i)  { static const char* n[numRates] = { "1/1", "1/2", "1/4", "1/8", "1/16" }; return n[std::clamp (i, 0, numRates - 1)]; }
    static const char* shapeName (int i) { static const char* n[numShapes] = { "SOFT", "HARD", "CLUB" }; return n[std::clamp (i, 0, numShapes - 1)]; }
    static double rateBeats (int i)      { static const double b[numRates] = { 4.0, 2.0, 1.0, 0.5, 0.25 }; return b[std::clamp (i, 0, numRates - 1)]; }

    /* how far down the sound is at a point of the period (0 = on the beat, 1 = the next one): 0 = full, 1 = gone */
    static float duck (float p, int shape)
    {
        p = std::clamp (p, 0.0f, 1.0f);
        switch (shape)
        {
            case 1:  { const float r = std::min (1.0f, p / 0.45f); return std::pow (1.0f - r, 3.0f); }           /* HARD: short and snappy */
            case 2:  { if (p < 0.08f) return 1.0f; const float r = std::min (1.0f, (p - 0.08f) / 0.8f);          /* CLUB: holds, then breathes back */
                       return 0.5f * (1.0f + std::cos (r * 3.14159265f)); }
            default: { const float r = std::min (1.0f, p / 0.75f); return std::pow (1.0f - r, 1.6f); }           /* SOFT: the classic */
        }
    }

    float sr = 44100, g = 1;
    void prepare (double rate) { sr = (float) rate; g = 1; }

    /* beat: where the block starts (in beats); bpb: beats per sample */
    void process (float* const* ch, int nch, int n, double beat, double bpb, float depth, int rate, int shape)
    {
        const double period = rateBeats (rate);
        const float smooth = 1.0f - std::exp (-1.0f / (0.0015f * sr));   /* 1.5 ms: no click when it drops */
        depth = std::clamp (depth, 0.0f, 1.0f);
        for (int i = 0; i < n; ++i)
        {
            double ph = std::fmod (beat + bpb * i, period) / period;
            if (ph < 0) ph += 1.0;
            const float target = 1.0f - depth * duck ((float) ph, shape);
            g += (target - g) * smooth;
            for (int c = 0; c < nch; ++c) ch[c][i] *= g;
        }
    }

    /* KICK / BEAT: the duck starts on each hit of the pattern (offs: sorted, beats from start, repeating every period,
       only between start and end) and lasts one rate step. No hit, or stopped: it breathes back to full. */
    void processHits (float* const* ch, int nch, int n, double beat, double bpb, float depth, int rate, int shape,
                      const double* offs, int nOffs, double start, double end, double period)
    {
        const double dur = rateBeats (rate);
        const float smooth = 1.0f - std::exp (-1.0f / (0.0015f * sr));
        depth = std::clamp (depth, 0.0f, 1.0f);
        for (int i = 0; i < n; ++i)
        {
            float target = 1.0f;
            const double b = beat + bpb * i;
            if (nOffs > 0 && period > 0 && b >= start)
            {
                const double rel = std::fmod (b - start, period);
                const double* it = std::upper_bound (offs, offs + nOffs, rel);
                double since = -1;
                if (it != offs) since = rel - *(it - 1);
                else if (b - start >= period) since = rel + period - offs[nOffs - 1];
                if (since >= 0 && b - since < end && since < dur)
                    target = 1.0f - depth * duck ((float) (since / dur), shape);
            }
            g += (target - g) * smooth;
            for (int c = 0; c < nch; ++c) ch[c][i] *= g;
        }
    }
};
