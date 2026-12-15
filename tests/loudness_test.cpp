/* Loudness: the EBU test case - a 1 kHz sine at -23 dBFS in both channels reads -23 LUFS; silence never counts */
#include "../src/Loudness.h"
#include <cstdio>
#include <vector>

int main()
{
    int fails = 0;
    for (double sr : { 44100.0, 48000.0, 96000.0 })
    {
        juce::LoudnessMeter m;
        m.prepare (sr);
        const float a = std::pow (10.0f, -23.0f / 20.0f);
        std::vector<float> l (512), r (512);
        long n = 0;
        for (int block = 0; block < (int) (sr * 10 / 512); ++block)
        {
            for (int i = 0; i < 512; ++i, ++n) l[(size_t) i] = r[(size_t) i] = a * (float) std::sin (2.0 * juce::MathConstants<double>::pi * 1000.0 * n / sr);
            m.process (l.data(), r.data(), 512);
        }
        /* then 10 s of silence: the gate keeps it out of the integrated value */
        std::fill (l.begin(), l.end(), 0.0f); std::fill (r.begin(), r.end(), 0.0f);
        for (int block = 0; block < (int) (sr * 10 / 512); ++block) m.process (l.data(), r.data(), 512);
        const float integ = m.integrated();
        std::printf ("%.0f Hz: integrated %.2f LUFS\n", sr, integ);
        if (std::abs (integ + 23.0f) > 0.3f) { std::printf ("FAIL: expected -23 LUFS\n"); ++fails; }
        if (m.shortTerm.load() > -69.0f) { std::printf ("FAIL: short-term should be silent now\n"); ++fails; }
    }
    return fails == 0 ? 0 : 1;
}
