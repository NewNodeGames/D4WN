/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
/* The console in every channel and on the mix bus: the sound of a classic British 80s large-format desk. Its amps and
 * VCA faders are nearly clean at normal levels (a touch of 2nd and 3rd harmonic, around 0.1 % at 0 dBFS), get thicker
 * when driven, and round off softly above about +3.5 dBFS instead of clipping hard. The EQ side of it (bells that
 * narrow as they boost, shelves with a small dip before the lift) lives in StripEq.h. Hidden, no knobs. */
#pragma once
#include <cmath>
#include <algorithm>
#ifndef D4WN_CONSOLE_DSP_ONLY
#include "Common.h"
#endif

struct ConsoleDsp
{
    float dcX[2] {}, dcY[2] {}, dcK = 0.9995f;

    void prepare (double sr) { dcK = (float) std::exp (-2.0 * 3.14159265358979 * 5.0 / sr); reset(); }
    void reset() { for (int c = 0; c < 2; ++c) dcX[c] = dcY[c] = 0; }

    /* the amp/VCA curve: x + a little x^2 (asymmetry) - a little x^3, then a soft round-off above 1.5 */
    static float curve (float x)
    {
        const float a = std::abs (x), knee = 1.5f;
        const float u = std::min (a, knee);
        float y = u - 0.004f * u * u * u;
        if (a > knee) y += 0.5f * std::tanh ((a - knee) / 0.5f) * (1.0f - 0.012f * knee * knee);
        const float e = std::min (a, 2.0f);
        return std::copysign (y, x) + 0.003f * e * e;
    }

    void process (float* const* ch, int nch, int n)
    {
        for (int c = 0; c < nch && c < 2; ++c)
        {
            float* d = ch[c];
            for (int i = 0; i < n; ++i)
            {
                const float y = curve (d[i]);
                const float o = y - dcX[c] + dcK * dcY[c];   /* the even part's DC goes */
                dcX[c] = y; dcY[c] = o;
                d[i] = std::isfinite (o) ? o : 0.0f;
            }
            if (! std::isfinite (dcY[c])) dcX[c] = dcY[c] = 0;
        }
    }
};

#ifndef D4WN_CONSOLE_DSP_ONLY
class ConsolePlugin : public te::Plugin
{
public:
    explicit ConsolePlugin (te::PluginCreationInfo info) : te::Plugin (info) {}
    ~ConsolePlugin() override { notifyListenersOfDeletion(); }

    static const char* getPluginName() { return "D4WN CONSOLE"; }
    static inline const char* xmlTypeName = "d4wnConsole";
    String getName() const override { return "CONSOLE"; }
    String getPluginType() override { return xmlTypeName; }
    String getShortName (int) override { return "CONS"; }
    String getSelectableDescription() override { return "D4WN console sound"; }
    int getNumOutputChannelsGivenInputs (int n) override { return jmin (n, 2); }
    te::Plugin::BusLayout getBusses() const override { return te::Plugin::BusLayout::singleStereoInOut(); }
    bool takesAudioInput() override { return true; }
    bool producesAudioWhenNoAudioInput() override { return false; }
    void initialise (const te::PluginInitialisationInfo& info) override { dsp.prepare (info.sampleRate); }
    void deinitialise() override {}
    void reset() override { dsp.reset(); }
    void applyToBuffer (const te::PluginRenderContext& fc) override
    {
        if (fc.destBuffer == nullptr) return;
        float* ch[2] = { fc.destBuffer->getWritePointer (0, fc.bufferStartSample),
                         fc.destBuffer->getWritePointer (jmin (1, fc.destBuffer->getNumChannels() - 1), fc.bufferStartSample) };
        dsp.process (ch, jmin (2, fc.destBuffer->getNumChannels()), fc.bufferNumSamples);
    }
    ConsoleDsp dsp;
};
#endif
