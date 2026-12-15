/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
/* Loudness after EBU R128 / ITU BS.1770: momentary (400 ms), short-term (3 s), integrated (gated). */
#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>
#include <cmath>

namespace juce {
struct LoudnessMeter
{
    /* K-weighting (BS.1770): a high shelf, then a high-pass - designed for any sample rate */
    struct Bq { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1[2] {}, z2[2] {};
        float run (int c, float x) { const double y = b0 * x + z1[c]; z1[c] = b1 * x - a1 * y + z2[c]; z2[c] = b2 * x - a2 * y; return (float) y; } };
    Bq shelf, hp;
    double fs = 48000;
    int subLen = 4800, subPos = 0;
    double subSum = 0;
    static constexpr int numSubs = 30;      /* 30 x 100 ms = 3 s */
    double subs[numSubs] {};
    int subIdx = 0, subsFilled = 0;
    /* integrated: a histogram of 400 ms blocks, 0.1 LU per bin from -70 to +5 LUFS */
    static constexpr int numBins = 750;
    std::atomic<uint32_t> hist[numBins] {};
    std::atomic<float> momentary { -70.0f }, shortTerm { -70.0f };
    std::atomic<bool> resetPending { false };

    void prepare (double sr)
    {
        fs = sr;
        subLen = jmax (1, (int) (sr * 0.1));
        {
            const double f0 = 1681.974450955533, G = 3.999843853973347, Q = 0.7071752369554196;
            const double K = std::tan (MathConstants<double>::pi * f0 / sr), Vh = std::pow (10.0, G / 20.0), Vb = std::pow (Vh, 0.4996667741545416);
            const double a0 = 1.0 + K / Q + K * K;
            shelf.b0 = (Vh + Vb * K / Q + K * K) / a0; shelf.b1 = 2.0 * (K * K - Vh) / a0; shelf.b2 = (Vh - Vb * K / Q + K * K) / a0;
            shelf.a1 = 2.0 * (K * K - 1.0) / a0; shelf.a2 = (1.0 - K / Q + K * K) / a0;
        }
        {
            const double f0 = 38.13547087602444, Q = 0.5003270373238773;
            const double K = std::tan (MathConstants<double>::pi * f0 / sr), a0 = 1.0 + K / Q + K * K;
            hp.b0 = 1.0; hp.b1 = -2.0; hp.b2 = 1.0; hp.a1 = 2.0 * (K * K - 1.0) / a0; hp.a2 = (1.0 - K / Q + K * K) / a0;
        }
        clearAll();
    }
    void clearAll()
    {
        for (auto* b : { &shelf, &hp }) for (int c = 0; c < 2; ++c) b->z1[c] = b->z2[c] = 0;
        subPos = 0; subSum = 0; subIdx = 0; subsFilled = 0;
        for (auto& s : subs) s = 0;
        for (auto& h : hist) h = 0;
        momentary = -70.0f; shortTerm = -70.0f;
    }
    static float lufs (double meanSquare) { return meanSquare > 1.0e-12 ? (float) (-0.691 + 10.0 * std::log10 (meanSquare)) : -70.0f; }

    void process (const float* l, const float* r, int n)
    {
        if (resetPending.exchange (false)) clearAll();
        for (int i = 0; i < n; ++i)
        {
            const float a = hp.run (0, shelf.run (0, l[i])), b = hp.run (1, shelf.run (1, r[i]));
            subSum += (double) a * a + (double) b * b;
            if (++subPos >= subLen)
            {
                subs[subIdx] = subSum / subLen;
                subIdx = (subIdx + 1) % numSubs;
                subsFilled = jmin (numSubs, subsFilled + 1);
                subPos = 0; subSum = 0;
                double m = 0, st = 0;
                for (int k = 0; k < 4; ++k) m += subs[(subIdx - 1 - k + numSubs) % numSubs];
                for (auto s : subs) st += s;
                const float mom = lufs (m / 4.0);
                momentary = mom;
                shortTerm = lufs (st / jmax (1, subsFilled));
                if (subsFilled >= 4 && mom > -70.0f)
                {
                    const int bin = jlimit (0, numBins - 1, (int) ((mom + 70.0f) * 10.0f));
                    hist[bin].fetch_add (1, std::memory_order_relaxed);
                }
            }
        }
    }
    /* message thread: the gated, integrated loudness of everything since the last reset */
    float integrated() const
    {
        double e = 0; uint64_t cnt = 0;
        auto energy = [] (int bin) { return std::pow (10.0, ((bin + 0.5) / 10.0 - 70.0 + 0.691) / 10.0); };
        for (int i = 0; i < numBins; ++i) { const auto c = hist[i].load (std::memory_order_relaxed); e += c * energy (i); cnt += c; }
        if (cnt == 0) return -70.0f;
        const float rel = lufs (e / (double) cnt) - 10.0f;
        e = 0; cnt = 0;
        for (int i = 0; i < numBins; ++i)
            if ((i + 0.5f) / 10.0f - 70.0f >= rel) { const auto c = hist[i].load (std::memory_order_relaxed); e += c * energy (i); cnt += c; }
        return cnt > 0 ? lufs (e / (double) cnt) : -70.0f;
    }
};

}
