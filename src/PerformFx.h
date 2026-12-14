/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
/* PERFORM: hold-to-play effects on the whole mix, in time with the song (LIVE pads):
 *  FILTER sweeps down while held, STUTTER repeats the last 1/16, TAPE STOP slows to a halt over a beat,
 *  ECHO throws a dotted-1/8 echo, WASH drowns it in reverb, RISER builds noise up over two bars.
 * Letting go brings everything back smoothly; echo and reverb tails ring out. Pure C++, testable on its own. */
#pragma once
#include <atomic>
#include <cmath>
#include <vector>
#include <algorithm>
#include <cstdint>

class PerformFx
{
public:
    enum Fx { filter, stutter, tapeStop, echo, wash, riser, numFx };
    std::atomic<bool> held[numFx] {};
    std::atomic<float> bpm { 120.0f };

    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        const int n = (int) (sr * 4.0f);
        for (auto* b : { &hist[0], &hist[1], &dly[0], &dly[1] }) b->assign ((size_t) n, 0.0f);
        for (auto& c : comb) for (auto& v : c) v.assign ((size_t) (sr * 0.05f), 0.0f);
        reset();
    }
    void reset()
    {
        for (auto* b : { &hist[0], &hist[1], &dly[0], &dly[1] }) std::fill (b->begin(), b->end(), 0.0f);
        for (auto& c : comb) for (auto& v : c) std::fill (v.begin(), v.end(), 0.0f);
        cutoff = 1.0f; lpz[0] = lpz[1] = 0; hpz[0] = hpz[1] = hpx[0] = hpx[1] = 0;
        tapeRate = 1.0f; tapePos = 0; stutterOn = false; riserAmt = 0; washAmt = 0; echoIn = 0;
        w = 0;
    }
    bool active() const
    {
        for (auto& h : held) if (h.load()) return true;
        return cutoff < 0.999f || tapeRate < 0.999f || riserAmt > 1.0e-4f || washAmt > 1.0e-4f || echoIn > 1.0e-4f || tailLeft > 0;
    }

    void process (float* const* ch, int nch, int n)
    {
        if (hist[0].empty() || nch < 1) return;
        float* L = ch[0];
        float* R = nch > 1 ? ch[1] : ch[0];
        const int H = (int) hist[0].size();
        const float beat = 60.0f / std::max (40.0f, bpm.load()) * sr;
        const float k = 1.0f / (0.02f * sr);   /* ~20 ms smoothing */
        bool any = false;
        for (auto& h : held) any = any || h.load();
        if (! any && ! active()) { for (int i = 0; i < n; ++i) { hist[0][(size_t) w] = L[i]; hist[1][(size_t) w] = R[i]; w = (w + 1) % H; } return; }
        tailLeft = (int) (sr * 6.0f);

        for (int i = 0; i < n; ++i)
        {
            hist[0][(size_t) w] = L[i];
            hist[1][(size_t) w] = R[i];
            float l = L[i], r = R[i];

            /* STUTTER: the 1/16 before the press, again and again */
            const int slice = std::max (64, (int) (beat / 4.0f));
            if (held[stutter].load())
            {
                if (! stutterOn) { stutterOn = true; stutterStart = (w - slice + H) % H; stutterPos = 0; }
                const int p = (stutterStart + stutterPos) % H;
                const float fade = std::min (1.0f, std::min ((float) stutterPos, (float) (slice - stutterPos)) / 64.0f);
                l = hist[0][(size_t) p] * fade; r = hist[1][(size_t) p] * fade;
                if (++stutterPos >= slice) stutterPos = 0;
            }
            else stutterOn = false;

            /* TAPE STOP: the playback rate falls to zero over a beat (reads behind the write head) */
            const float rateTarget = held[tapeStop].load() ? 0.0f : 1.0f;
            if (held[tapeStop].load()) tapeRate = std::max (0.0f, tapeRate - 1.0f / beat);
            else tapeRate += (rateTarget - tapeRate) * k * 4.0f;
            if (tapeRate < 0.999f)
            {
                tapePos += 1.0f - tapeRate;                         /* how far it lags behind */
                tapePos = std::min (tapePos, (float) H - 4.0f);
                float rp = (float) w - tapePos;
                while (rp < 0) rp += (float) H;
                const int a = (int) rp, b = (a + 1) % H;
                const float f = rp - (float) a;
                l = (hist[0][(size_t) a] * (1 - f) + hist[0][(size_t) b] * f) * std::min (1.0f, tapeRate * 4.0f);
                r = (hist[1][(size_t) a] * (1 - f) + hist[1][(size_t) b] * f) * std::min (1.0f, tapeRate * 4.0f);
            }
            else tapePos = 0;

            /* FILTER: low-pass sweeping down over a bar while held */
            const float cutTarget = held[filter].load() ? 0.0f : 1.0f;
            cutoff += (cutTarget - cutoff) * (held[filter].load() ? 1.0f / (beat * 4.0f) * 3.0f : k);
            if (cutoff < 0.999f)
            {
                const float hz = 200.0f * std::pow (100.0f, cutoff);
                const float g = 1.0f - std::exp (-2.0f * 3.14159265f * hz / sr);
                lpz[0] += g * (l - lpz[0]); lpz[1] += g * (r - lpz[1]);
                lpz[0] += 0.0f;
                l = lpz[0]; r = lpz[1];
            }
            else { lpz[0] = l; lpz[1] = r; }

            /* ECHO: dotted 1/8, fed only while held */
            echoIn += ((held[echo].load() ? 1.0f : 0.0f) - echoIn) * k;
            {
                const int D = (int) dly[0].size();
                const int len = std::min (D - 1, (int) (beat * 0.75f));
                const int rp = (dw - len + D) % D;
                const float el = dly[0][(size_t) rp], er = dly[1][(size_t) rp];
                dly[0][(size_t) dw] = l * echoIn + er * 0.55f;   /* ping-pong */
                dly[1][(size_t) dw] = r * echoIn + el * 0.55f;
                dw = (dw + 1) % D;
                l += el; r += er;
            }

            /* WASH: a dense comb reverb fed while held */
            washAmt += ((held[wash].load() ? 1.0f : 0.0f) - washAmt) * k * 0.5f;
            {
                float in = (l + r) * 0.5f * washAmt, outL = 0, outR = 0;
                static const float fb[4] = { 0.84f, 0.85f, 0.86f, 0.87f };
                static const float len[4] = { 0.0297f, 0.0371f, 0.0411f, 0.0437f };
                for (int c = 0; c < 4; ++c)
                    for (int s = 0; s < 2; ++s)
                    {
                        auto& v = comb[c][s];
                        const int L2 = std::max (16, std::min ((int) v.size() - 1, (int) (len[c] * sr) + s * 23));
                        const int p = cw % L2;
                        const float y = v[(size_t) p];
                        v[(size_t) p] = in + y * fb[c];
                        (s == 0 ? outL : outR) += y * 0.25f;
                    }
                ++cw;
                l += outL * 0.8f; r += outR * 0.8f;
            }

            /* RISER: noise high-passed, swelling over two bars */
            if (held[riser].load()) riserAmt = std::min (1.0f, riserAmt + 1.0f / (beat * 8.0f));
            else riserAmt = std::max (0.0f, riserAmt - k);
            if (riserAmt > 1.0e-4f)
            {
                rng = rng * 1664525u + 1013904223u;
                const float noise = ((float) (rng >> 9) / 4194304.0f - 1.0f);
                const float hz = 300.0f + 9000.0f * riserAmt * riserAmt;
                const float a = std::exp (-2.0f * 3.14159265f * hz / sr);
                for (int s = 0; s < 2; ++s)
                {
                    const float y = a * (hpz[s] + noise - hpx[s]);
                    hpx[s] = noise; hpz[s] = y;
                }
                const float lvl = riserAmt * riserAmt * 0.25f;
                l += hpz[0] * lvl; r += hpz[1] * lvl;
            }

            L[i] = l;
            if (nch > 1) R[i] = r;
            w = (w + 1) % H;
        }
        tailLeft = std::max (0, tailLeft - n);
    }

private:
    float sr = 44100.0f;
    std::vector<float> hist[2], dly[2];
    std::vector<float> comb[4][2];
    int w = 0, dw = 0, cw = 0;
    bool stutterOn = false;
    int stutterStart = 0, stutterPos = 0, tailLeft = 0;
    float tapeRate = 1.0f, tapePos = 0, cutoff = 1.0f, lpz[2] {}, echoIn = 0, washAmt = 0, riserAmt = 0, hpz[2] {}, hpx[2] {};
    uint32_t rng = 12345;
};
