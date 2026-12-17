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

/* The console's channel dynamics: a feed-forward VCA compressor that hears roughly what the ear hears (a fast RMS-ish
 * detector, stereo-linked), a 6 dB soft knee, a fast but not clicky attack, and a release that gets slower the
 * longer it has been squeezing (short hits recover fast, sustained parts don't pump). Every setting glides, so turning
 * AMOUNT during playback never steps the gain. */
struct ConsoleCompDsp
{
    float sr = 48000, ms = 0, gr = 0, grSlow = 0, thr = 0, inv = 1, mk = 0, kDet = 0, kSet = 0;
    bool set = false;

    void prepare (double rate)
    {
        sr = (float) rate; ms = gr = grSlow = 0; set = false;
        kDet = 1.0f - std::exp (-1.0f / (0.002f * sr));
        kSet = 1.0f - std::exp (-1.0f / (0.02f * sr));
    }
    float lastGrDb() const { return gr; }

    /* thrDb, ratio as 1/ratio (like the engine stores it), attack/release in ms, make-up in dB; sc = an optional
       side chain (mono) that is heard instead of the signal */
    bool progAttack = false;   /* CHANNEL: the attack runs from attMs (big overshoot) up to ~3.75x (barely over) */

    void process (float* L, float* R, int n, float thrDb, float ratioInv, float attMs, float relMs, float outDb, const float* sc = nullptr, float scGain = 1.0f)
    {
        if (! set) { thr = thrDb; inv = ratioInv; mk = outDb; set = true; }
        const float kA = 1.0f - std::exp (-1.0f / (std::max (0.1f, attMs) * 0.001f * sr));
        const float kR = 1.0f - std::exp (-1.0f / (std::max (5.0f, relMs) * 0.001f * sr));
        const float kRs = kR * 0.25f, knee = 6.0f;
        for (int i = 0; i < n; ++i)
        {
            thr += (thrDb - thr) * kSet; inv += (ratioInv - inv) * kSet; mk += (outDb - mk) * kSet;
            const float x = sc != nullptr ? std::abs (sc[i] * scGain) : std::max (std::abs (L[i]), std::abs (R[i]));
            ms += (x * x - ms) * kDet;
            const float lvl = 10.0f * std::log10 (std::max (1.0e-10f, ms)) + 3.0f;   /* +3: a sine's RMS reads as its peak */
            const float over = lvl - thr, slope = 1.0f - inv;
            float tgt = 0.0f;
            if (over > knee * 0.5f) tgt = over * slope;
            else if (over > -knee * 0.5f) { const float k = over + knee * 0.5f; tgt = slope * k * k / (2.0f * knee); }
            if (tgt > gr)
            {
                const float ka = progAttack ? kA / (1.0f + 2.75f * (1.0f - std::min (1.0f, (tgt - gr) / 8.0f))) : kA;
                gr += (tgt - gr) * ka; grSlow += (gr - grSlow) * kRs;
            }
            else
            {
                grSlow += (tgt - grSlow) * kRs;                       /* the slow part of the release */
                gr += (std::max (tgt, grSlow * 0.7f) - gr) * kR;      /* fast down to what the slow part still holds */
            }
            const float g = std::pow (10.0f, (mk - gr) / 20.0f);
            L[i] *= g; if (R != L) R[i] *= g;
        }
        if (! std::isfinite (gr) || ! std::isfinite (ms)) { gr = grSlow = ms = 0; }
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

/* the channel compressor in songs with the console sound: the engine's compressor (same knobs, same mixer controls,
   same side chain), but with the console's dynamics inside */
class ConsoleCompPlugin : public te::CompressorPlugin
{
public:
    explicit ConsoleCompPlugin (te::PluginCreationInfo info) : te::CompressorPlugin (info) {}
    static inline const char* xmlTypeName = "d4wnConsoleComp";
    String getPluginType() override { return xmlTypeName; }
    void initialise (const te::PluginInitialisationInfo& info) override { te::CompressorPlugin::initialise (info); dsp.prepare (info.sampleRate); }
    void reset() override { dsp.prepare (sampleRate); }
    void applyToBuffer (const te::PluginRenderContext& fc) override
    {
        if (fc.destBuffer == nullptr) return;
        auto& b = *fc.destBuffer;
        float* L = b.getWritePointer (0, fc.bufferStartSample);
        float* R = b.getNumChannels() > 1 ? b.getWritePointer (1, fc.bufferStartSample) : L;
        dsp.progAttack = (int) state.getProperty ("d4wnComp", 0) == 4;
        const float* sc = useSidechainTrigger.get() && b.getNumChannels() > 2 ? b.getReadPointer (2, fc.bufferStartSample) : nullptr;
        dsp.process (L, R, fc.bufferNumSamples, Decibels::gainToDecibels (thresholdGain.getCurrentValue(), -60.0f), ratio.getCurrentValue(),
                     attackMs.getCurrentValue(), releaseMs.getCurrentValue(), outputDb.getCurrentValue(), sc, Decibels::decibelsToGain (sidechainDb.getCurrentValue()));
    }
    ConsoleCompDsp dsp;
};
#endif
