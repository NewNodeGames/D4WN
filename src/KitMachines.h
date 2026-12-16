/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
/* KitMachines - the synthesized voices of D4WN KIT (in the spirit of a six-machine FM groovebox): every lane can be
 * a SAMPLE or one of six machines, each played by the same six knobs:
 *   PITCH    the base note of the machine
 *   DECAY    how long it rings
 *   COLOR    the machine's main character (click and drive, noise, brightness, FM depth, chord type)
 *   SHAPE    the second character (punch, noise band, metal spread, FM ratio, wave shape, voicing)
 *   SWEEP    how far the pitch falls at the hit
 *   CONTOUR  how fast it falls
 * No JUCE here except a few helpers: the tests run it alone. */
#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>

namespace kit
{
enum Machine { M_SAMPLE, M_KICK, M_SNARE, M_METAL, M_PERC, M_TONE, M_CHORD, NMACHINE };
inline const char* machineName (int m)
{
    static const char* n[NMACHINE] = { "SAMPLE", "KICK", "SNARE", "METAL", "PERC", "TONE", "CHORD" };
    return n[std::clamp (m, 0, NMACHINE - 1)];
}

/* the six knobs (0..1) of a machine voice */
struct MachineKnobs { float pitch = 0.5f, decay = 0.4f, color = 0.4f, shape = 0.5f, sweep = 0.3f, contour = 0.4f; };

inline float machineHz (int m, float pitch)
{
    switch (m)
    {
        case M_KICK:  return 28.0f * std::pow (5.0f, pitch);     /* 28 .. 140 Hz */
        case M_SNARE: return 100.0f * std::pow (5.0f, pitch);    /* 100 .. 500 */
        case M_METAL: return 180.0f * std::pow (10.0f, pitch);   /* 180 .. 1800 */
        case M_PERC:  return 50.0f * std::pow (20.0f, pitch);    /* 50 .. 1000 */
        default:      return 32.7f * std::pow (64.0f, pitch);    /* C1 .. C7 */
    }
}
inline float machineDecayS (float d) { return 0.015f + d * d * 3.5f; }

struct MachineVoice
{
    int machine = M_KICK;
    double sr = 48000.0;
    float ph[6] {}, mph = 0, env = 1, penv = 1, click = 1, n1 = 0, n2 = 0, hp = 0, lp = 0;
    uint32_t rnd = 22222;
    float dec = 0.999f, pdec = 0.99f, cdec = 0.9f, tuneMul = 1.0f;   /* tuneMul: the step's PITCH lock */

    void start (int m, const MachineKnobs& k, double sampleRate)
    {
        machine = m; sr = sampleRate;
        for (auto& p : ph) p = 0;
        mph = 0; env = 1; penv = 1; click = 1; n1 = n2 = hp = lp = 0;
        dec = std::exp (-6.9f / (machineDecayS (k.decay) * (float) sr));
        pdec = std::exp (-6.9f / ((0.004f + k.contour * k.contour * 0.4f) * (float) sr));
        cdec = std::exp (-6.9f / (0.003f * (float) sr));
    }

    float noise() { rnd ^= rnd << 13; rnd ^= rnd >> 17; rnd ^= rnd << 5; return (float) (int32_t) rnd * (1.0f / 2147483648.0f); }
    static float sine (float p) { return std::sin (p * 6.2831853f); }
    void adv (float& p, float hz) { p += hz / (float) sr; p -= std::floor (p); }
    /* a 2-pole band pass on the noise, centre f */
    float band (float x, float f, float q)
    {
        const float g = std::tan (3.14159265f * std::min (f, (float) sr * 0.45f) / (float) sr), r = 1.0f / q;
        const float hpv = (x - (r + g) * n1 - n2) / (1 + g * (g + r));
        const float bp = g * hpv + n1; n1 = g * hpv + bp;
        const float lpv = g * bp + n2; n2 = g * bp + lpv;
        return bp;
    }

    /* one sample; false when it has died away */
    bool next (const MachineKnobs& k, float& out)
    {
        const float base = machineHz (machine, k.pitch);
        const float sweepAmt = machine == M_KICK ? k.sweep * 10.0f : k.sweep * 3.0f;
        const float hz = base * tuneMul * (1.0f + sweepAmt * penv);
        float y = 0;
        switch (machine)
        {
            case M_KICK:
            {
                adv (ph[0], hz);
                /* SHAPE: punch (long body) .. boom (round) - how the body follows the envelope */
                const float body = std::pow (env, 0.35f + 1.6f * (1.0f - k.shape));
                y = sine (ph[0]) * body;
                y += noise() * click * k.color * 0.6f;                       /* the click */
                const float drv = 1.0f + k.color * 5.0f;
                y = std::tanh (y * drv) / std::tanh (drv);
                break;
            }
            case M_SNARE:
            {
                adv (ph[0], hz); adv (ph[1], hz * 1.47f);
                const float tone = (sine (ph[0]) + 0.5f * sine (ph[1])) * env * env * env;
                const float nz = band (noise(), 1200.0f + k.shape * 7000.0f, 0.8f) * 1.4f * env;
                y = tone * (1.0f - k.color) + nz * (0.3f + k.color);
                break;
            }
            case M_METAL:
            {
                /* six square partials at inharmonic ratios, spread by SHAPE; COLOR: how bright */
                static const float ratio[6] = { 1.0f, 1.342f, 1.2312f, 1.6532f, 1.9523f, 2.1523f };
                float s = 0;
                for (int i = 0; i < 6; ++i) { adv (ph[i], hz * (1.0f + (ratio[i] - 1.0f) * (0.4f + 1.2f * k.shape))); s += ph[i] < 0.5f ? 1.0f : -1.0f; }
                s *= 1.0f / 6.0f;
                /* a one-pole high pass, cutoff by COLOR */
                const float a = std::exp (-6.2831853f * (300.0f + k.color * 6000.0f) / (float) sr);
                hp = a * (hp + s - lp); lp = s;
                y = hp * env;
                break;
            }
            case M_PERC:
            {
                /* two-operator FM: SHAPE picks the ratio, COLOR the depth, the depth falls with the pitch envelope */
                const float ratio = 0.5f + std::round (k.shape * 14.0f) * 0.5f;
                adv (mph, hz * ratio);
                const float idx = k.color * 7.0f * (0.3f + 0.7f * penv);
                adv (ph[0], hz);
                y = sine (ph[0] + idx * sine (mph) * 0.159f) * env;
                break;
            }
            case M_TONE:
            {
                adv (mph, hz * 2.0f); adv (ph[0], hz);
                float s = sine (ph[0] + k.color * 2.5f * sine (mph) * 0.159f);
                /* SHAPE: sine .. folded */
                const float fold = 1.0f + k.shape * 4.0f;
                s = std::sin (s * fold * 1.5707963f);
                y = s * env;
                break;
            }
            case M_CHORD:
            {
                /* COLOR picks the chord, SHAPE spreads the voicing */
                static const int chords[6][4] = { { 0, 4, 7, 12 }, { 0, 3, 7, 12 }, { 0, 5, 7, 12 }, { 0, 4, 7, 11 }, { 0, 3, 7, 10 }, { 0, 7, 12, 19 } };
                const int c = std::clamp ((int) (k.color * 5.99f), 0, 5);
                float s = 0;
                for (int i = 0; i < 4; ++i)
                {
                    const float semi = (float) chords[c][i] + (i > 1 ? k.shape * 12.0f : 0.0f);
                    adv (ph[i], hz * std::pow (2.0f, semi / 12.0f));
                    const float p = ph[i];
                    s += (2.0f * p - 1.0f) * 0.35f + sine (p) * 0.65f;      /* a soft saw */
                }
                y = s * 0.3f * env;
                break;
            }
            default: break;
        }
        env *= dec; penv *= pdec; click *= cdec;
        out = y * 0.5f;   /* -6 dB: eight lanes together keep their headroom */
        return env > 0.0002f;
    }
};
} // namespace kit
