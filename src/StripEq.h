/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
/* The channel strip's EQ: low shelf, two bells, high shelf. Built on state-variable filters (trapezoidal, after
 * A. Simper) whose settings glide sample by sample, so dragging a node on the curve never clicks or crackles
 * (the engine's 4-band EQ swaps its filter coefficients once per block, which does).
 * With the console sound on (every new song) it curves like a classic British 80s console EQ: the bells get narrower
 * the more they boost or cut (gentle and wide for small moves, focused for big ones), the shelves dip a little
 * before they lift (and the other way round). */
#pragma once
#include "Common.h"

class StripEqPlugin : public te::Plugin
{
public:
    static constexpr float minFreq = 20.0f, maxFreq = 20000.0f, minGain = -20.0f, maxGain = 20.0f, minQ = 0.1f, maxQ = 4.0f;
    enum Type { lowShelf, bell, highShelf };

    explicit StripEqPlugin (te::PluginCreationInfo info) : te::Plugin (info)
    {
        auto* um = getUndoManager();
        static const char* ids[4][3] = { { "loFreq", "loGain", "loQ" }, { "midFreq1", "midGain1", "midQ1" },
                                         { "midFreq2", "midGain2", "midQ2" }, { "hiFreq", "hiGain", "hiQ" } };
        static const char* names[4] = { "Low", "Mid 1", "Mid 2", "High" };
        const float defF[4] = { 80.0f, 400.0f, 2500.0f, 9000.0f };
        for (int b = 0; b < 4; ++b)
        {
            values[b][0].referTo (state, ids[b][0], um, defF[b]);
            values[b][1].referTo (state, ids[b][1], um, 0.0f);
            values[b][2].referTo (state, ids[b][2], um, 0.7f);
            auto f = addParam (ids[b][0], String (names[b]) + " freq", { minFreq, maxFreq },
                               [] (float v) { return String (roundToInt (v)) + " Hz"; }, [] (const String& s) { return s.getFloatValue(); });
            auto g = addParam (ids[b][1], String (names[b]) + " gain", { minGain, maxGain },
                               [] (float v) { return String (v, 1) + " dB"; }, [] (const String& s) { return s.getFloatValue(); });
            auto q = addParam (ids[b][2], String (names[b]) + " Q", { minQ, maxQ },
                               [] (float v) { return String (v, 2); }, [] (const String& s) { return s.getFloatValue(); });
            f->attachToCurrentValue (values[b][0]);
            g->attachToCurrentValue (values[b][1]);
            q->attachToCurrentValue (values[b][2]);
            band[b] = { f, g, q };
        }
        loFreq = band[0].f; loGain = band[0].g; loQ = band[0].q;
        midFreq1 = band[1].f; midGain1 = band[1].g; midQ1 = band[1].q;
        midFreq2 = band[2].f; midGain2 = band[2].g; midQ2 = band[2].q;
        hiFreq = band[3].f; hiGain = band[3].g; hiQ = band[3].q;
    }
    ~StripEqPlugin() override
    {
        notifyListenersOfDeletion();
        for (auto& b : band) { b.f->detachFromCurrentValue(); b.g->detachFromCurrentValue(); b.q->detachFromCurrentValue(); }
    }

    static const char* getPluginName() { return "D4WN EQ"; }
    static inline const char* xmlTypeName = "d4wnEq";
    String getName() const override { return "D4WN EQ"; }
    String getPluginType() override { return xmlTypeName; }
    String getShortName (int) override { return "EQ"; }
    String getSelectableDescription() override { return "D4WN channel EQ"; }
    int getNumOutputChannelsGivenInputs (int n) override { return jmin (n, 2); }
    te::Plugin::BusLayout getBusses() const override { return te::Plugin::BusLayout::singleStereoInOut(); }
    bool takesAudioInput() override { return true; }
    bool producesAudioWhenNoAudioInput() override { return false; }

    void initialise (const te::PluginInitialisationInfo& info) override { sr = info.sampleRate; reset(); first = true; }
    void deinitialise() override {}
    void reset() override { for (auto& b : st) for (auto& c : b) c = {}; }

    void restorePluginStateFromValueTree (const ValueTree& v) override
    {
        te::copyValueTree (state, v, nullptr);
        for (auto* p : getAutomatableParameters()) p->updateFromAttachedValue();
    }

    void applyToBuffer (const te::PluginRenderContext& fc) override
    {
        if (fc.destBuffer == nullptr) return;
        const int nch = jmin (2, fc.destBuffer->getNumChannels()), n = fc.bufferNumSamples;
        float target[4][3];
        bool flat = true;
        for (int b = 0; b < 4; ++b)
        {
            target[b][0] = jlimit (minFreq, maxFreq, band[b].f->getCurrentValue());
            target[b][1] = jlimit (minGain, maxGain, band[b].g->getCurrentValue());
            target[b][2] = jlimit (minQ, maxQ, band[b].q->getCurrentValue());
            flat = flat && std::abs (target[b][1]) < 0.01f && std::abs (cur[b][1]) < 0.01f;
        }
        if (first) { std::memcpy (cur, target, sizeof cur); first = false; }
        if (flat) { std::memcpy (cur, target, sizeof cur); return; }   /* nothing to do: bit-exact */

        /* the settings glide (about 20 ms); the filters are recomputed every 16 samples, which an SVF takes
           without a click */
        const float glide = 1.0f - std::exp (-16.0f / (0.02f * (float) sr));
        for (int start = 0; start < n; start += 16)
        {
            const int len = jmin (16, n - start);
            Coef c[4];
            for (int b = 0; b < 4; ++b)
            {
                cur[b][0] *= std::pow (target[b][0] / cur[b][0], glide);     /* frequency glides on a log scale */
                cur[b][1] += (target[b][1] - cur[b][1]) * glide;
                cur[b][2] += (target[b][2] - cur[b][2]) * glide;
                c[b] = coef (typeOf (b), cur[b][0], cur[b][1], cur[b][2], sr, isConsole());
            }
            for (int ch = 0; ch < nch; ++ch)
            {
                float* d = fc.destBuffer->getWritePointer (ch, fc.bufferStartSample + start);
                for (int b = 0; b < 4; ++b)
                {
                    if (std::abs (cur[b][1]) < 0.005f) continue;
                    auto& s = st[b][ch];
                    const auto& k = c[b];
                    for (int i = 0; i < len; ++i)
                    {
                        const float v0 = d[i];
                        const float v3 = v0 - s.ic2;
                        const float v1 = k.a1 * s.ic1 + k.a2 * v3;
                        const float v2 = s.ic2 + k.a2 * s.ic1 + k.a3 * v3;
                        s.ic1 = 2.0f * v1 - s.ic1;
                        s.ic2 = 2.0f * v2 - s.ic2;
                        d[i] = k.m0 * v0 + k.m1 * v1 + k.m2 * v2;
                    }
                    if (! std::isfinite (s.ic1) || ! std::isfinite (s.ic2)) s = {};
                }
            }
        }
    }

    /* the curve for the mixer: exactly the filters' response */
    float getDBGainAtFrequency (float f) const
    {
        double re = 1.0, im = 0.0;   /* product of the bands' complex gains */
        for (int b = 0; b < 4; ++b)
        {
            const float gain = jlimit (minGain, maxGain, band[b].g->getCurrentValue());
            if (std::abs (gain) < 0.005f) continue;
            const auto k = coef (typeOf (b), jlimit (minFreq, maxFreq, band[b].f->getCurrentValue()), gain,
                                 jlimit (minQ, maxQ, band[b].q->getCurrentValue()), 48000.0, isConsole());
            const double w = std::tan (MathConstants<double>::pi * jmin ((double) f, 23900.0) / 48000.0) / k.g;
            /* s = jw: LP = 1/(s^2+ks+1), BP = s/(...) */
            const double dr = 1.0 - w * w, di = k.k * w, den = dr * dr + di * di;
            const double lpr = dr / den, lpi = -di / den;
            const double bpr = (w * di) / den, bpi = (w * dr) / den;
            const double hr = k.m0 + k.m1 * bpr + k.m2 * lpr, hi = k.m1 * bpi + k.m2 * lpi;
            const double nr = re * hr - im * hi, ni = re * hi + im * hr;
            re = nr; im = ni;
        }
        return (float) (10.0 * std::log10 (jmax (1.0e-12, re * re + im * im)));
    }

    static inline const Identifier consoleID { "console" };
    bool isConsole() const { return (bool) state.getProperty (consoleID, false); }

    te::AutomatableParameter::Ptr loFreq, loGain, loQ, midFreq1, midGain1, midQ1, midFreq2, midGain2, midQ2, hiFreq, hiGain, hiQ;

private:
    struct Band { te::AutomatableParameter::Ptr f, g, q; };
    struct Coef { float g = 0, k = 1, a1 = 0, a2 = 0, a3 = 0, m0 = 1, m1 = 0, m2 = 0; };
    struct State { float ic1 = 0, ic2 = 0; };
    Band band[4];
    CachedValue<float> values[4][3];
    float cur[4][3] {};
    State st[4][2];
    double sr = 44100.0;
    bool first = true;

    static Type typeOf (int b) { return b == 0 ? lowShelf : (b == 3 ? highShelf : bell); }

    static Coef coef (Type t, float freq, float db, float q, double sampleRate, bool console = false)
    {
        Coef c;
        if (console)
        {
            if (t == bell) q = jlimit (0.2f, 8.0f, q * (0.6f + 0.08f * std::abs (db)));   /* proportional Q */
            else q = jlimit (0.2f, 2.0f, q * 1.3f);                                          /* the shelf's dip and bump */
        }
        const float A = std::pow (10.0f, db / 40.0f);
        const float w = (float) std::tan (MathConstants<double>::pi * jmin ((double) freq, sampleRate * 0.49) / sampleRate);
        switch (t)
        {
            case bell:      c.g = w;               c.k = 1.0f / (q * A); c.m0 = 1;     c.m1 = c.k * (A * A - 1); c.m2 = 0;         break;
            case lowShelf:  c.g = w / std::sqrt (A); c.k = 1.0f / q;     c.m0 = 1;     c.m1 = c.k * (A - 1);     c.m2 = A * A - 1; break;
            case highShelf: c.g = w * std::sqrt (A); c.k = 1.0f / q;     c.m0 = A * A; c.m1 = c.k * (1 - A) * A; c.m2 = 1 - A * A; break;
        }
        c.a1 = 1.0f / (1.0f + c.g * (c.g + c.k));
        c.a2 = c.g * c.a1;
        c.a3 = c.g * c.a2;
        return c;
    }
};
