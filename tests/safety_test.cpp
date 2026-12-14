// The master's ear protection: every bad case ends finite, at or below -3 dBFS, without DC.
#include "../src/SafetyDsp.h"
#include <cstdio>
#include <cmath>
#include <limits>
#include <vector>

static int fails = 0;
#define CHECK(c, msg) do { if (! (c)) { std::printf ("FAIL: %s\n", msg); ++fails; } } while (0)

static void run (const char* name, float (*gen) (int, int))
{
    SafetyDsp d; d.prepare (48000.0);
    const int n = 512, blocks = 400;
    std::vector<float> l (n), r (n);
    double sum = 0; long count = 0; float peak = 0; bool finite = true;
    for (int b = 0; b < blocks; ++b)
    {
        for (int i = 0; i < n; ++i) { l[i] = gen (b * n + i, 0); r[i] = gen (b * n + i, 1); }
        float* ch[2] = { l.data(), r.data() };
        d.process (ch, 2, n);
        for (int i = 0; i < n; ++i)
            for (float v : { l[i], r[i] })
            {
                finite &= std::isfinite (v);
                peak = std::max (peak, std::abs (v));
                if (b > blocks / 2) { sum += v; ++count; }
            }
    }
    std::printf ("%-12s peak %.4f  dc %.5f\n", name, peak, sum / (double) count);
    CHECK (finite, name);
    CHECK (peak <= SafetyDsp::ceiling + 1e-6f, name);
    CHECK (std::abs (sum / (double) count) < 0.01, name);
}

int main()
{
    run ("loud sine", [] (int i, int) { return 40.0f * std::sin ((float) i * 0.05f); });
    run ("dc offset", [] (int i, int) { return 0.9f + 0.1f * std::sin ((float) i * 0.01f); });
    run ("nan burst", [] (int i, int) { return (i / 512) % 7 == 3 ? std::numeric_limits<float>::quiet_NaN() : 0.5f * std::sin ((float) i * 0.02f); });
    run ("inf", [] (int i, int c) { return c == 1 && (i / 512) % 5 == 1 ? std::numeric_limits<float>::infinity() : 2.0f * std::sin ((float) i * 0.3f); });
    run ("feedback", [] (int i, int) { return std::pow (1.001f, (float) (i % 20000)) * std::sin ((float) i * 0.7f); });
    if (fails == 0) std::printf ("safety: all good\n");
    return fails == 0 ? 0 : 1;
}
