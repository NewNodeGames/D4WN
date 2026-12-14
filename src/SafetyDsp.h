/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
#pragma once
#include <algorithm>
#include <cmath>

/* the DSP on its own, so the test can drive it without an engine */
struct SafetyDsp
{
    static constexpr float ceiling = 0.70794578f;    /* -3 dBFS */
    float gain = 1.0f, release = 0.9997f, x1[2] {}, y1[2] {};

    void prepare (double sampleRate) { release = (float) std::exp (-1.0 / (0.08 * sampleRate)); reset(); }
    void reset() { gain = 1.0f; x1[0] = x1[1] = y1[0] = y1[1] = 0.0f; }

    void process (float** ch, int nCh, int n)
    {
        nCh = std::min (2, nCh);
        for (int c = 0; c < nCh; ++c)
            for (int i = 0; i < n; ++i)
                if (! std::isfinite (ch[c][i])) { for (int k = 0; k < nCh; ++k) std::fill (ch[k], ch[k] + n, 0.0f); reset(); return; }
        for (int i = 0; i < n; ++i)
        {
            float peak = 0.0f;
            for (int c = 0; c < nCh; ++c)
            {
                const float x = ch[c][i];
                const float y = x - x1[c] + 0.9995f * y1[c];
                x1[c] = x; y1[c] = y;
                ch[c][i] = y;
                peak = std::max (peak, std::abs (y));
            }
            const float need = peak > ceiling ? ceiling / peak : 1.0f;
            gain = std::min (need, gain * release + (1.0f - release));
            for (int c = 0; c < nCh; ++c) ch[c][i] = std::clamp (ch[c][i] * gain, -ceiling, ceiling);
        }
    }
};

