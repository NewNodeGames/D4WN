// D4WN MASTER: louder with drive, never above its ceiling, finite, bass in mono.
#include "../src/MasterDsp.h"
#include <cstdio>
#include <random>
static int fails = 0;
#define CHECK(c, msg) do { if (! (c)) { std::printf ("FAIL: %s\n", msg); ++fails; } } while (0)

struct Result { float peak, loud; bool finite; double sideLow; };

static Result run (float drive, float amp, bool stereoBass)
{
    MasterDsp d; d.prepare (48000);
    MasterParams p; p.drive = drive; MasterMeters m;
    std::mt19937 rng (7); std::normal_distribution<float> nd (0, 1);
    const int n = 480; std::vector<float> l (n), r (n);
    float peak = 0; bool finite = true; double sideLow = 0; float b0 = 0, b1 = 0;
    for (int blk = 0; blk < 800; ++blk)
    {
        for (int i = 0; i < n; ++i)
        {
            const float t = (float) (blk * n + i) / 48000.0f;
            const float bass = std::sin (6.2831853f * 55.0f * t);
            const float noise = 0.25f * nd (rng);
            b0 = 0.98f * b0 + 0.02f * noise; b1 = noise - b0;                 /* some colour */
            l[i] = amp * (bass + 0.5f * b1 + (stereoBass ? 0.5f * bass : 0.0f));
            r[i] = amp * (bass + 0.5f * b1 - (stereoBass ? 0.5f * bass : 0.0f));
        }
        float* ch[2] = { l.data(), r.data() };
        d.process (ch, 2, n, p, m);
        for (int i = 0; i < n; ++i)
        {
            finite &= std::isfinite (l[i]) && std::isfinite (r[i]);
            peak = std::max ({ peak, std::abs (l[i]), std::abs (r[i]) });
            if (blk > 600) sideLow += std::abs (l[i] - r[i]);
        }
    }
    return { peak, m.loudness.load(), finite, sideLow };
}


/* knob turned fast while music plays: setting a knob between two extremes on every block must not click.
   Clicks show up as a jump in the second difference of the output; a smooth sine mix has tiny ones. */
static float roughness (int which, float a, float b, bool toggle)
{
    MasterDsp d; d.prepare (48000); MasterParams p; MasterMeters m;
    std::vector<float> l (256), r (256);
    float worst = 0, y1[2] = {}, y2[2] = {};
    for (int blk = 0; blk < 400; ++blk)
    {
        const float v = toggle ? ((blk & 1) ? a : b) : a;
        switch (which)
        {
            case 0: p.lowEnd = v; break;   case 1: p.air = v; break;     case 2: p.dynamics = v; break;
            case 3: p.glue = v; break;     case 4: p.exciter = v; break; case 5: p.width = v; break;
            case 6: p.drive = v; break;    case 7: p.ceilingDb = v; break;
            default: p.on[which - 8] = v > 0.5f; break;
        }
        for (int i = 0; i < 256; ++i)
        {
            const float t = (float) (blk * 256 + i) / 48000.0f;
            l[i] = 0.25f * std::sin (6.2831853f * 110.0f * t) + 0.08f * std::sin (6.2831853f * 1760.0f * t);
            r[i] = 0.25f * std::sin (6.2831853f * 165.0f * t) + 0.08f * std::sin (6.2831853f * 2640.0f * t);
        }
        float* ch[2] = { l.data(), r.data() };
        d.process (ch, 2, 256, p, m);
        for (int i = 0; i < 256; ++i)
            for (int c = 0; c < 2; ++c)
            {
                const float y = ch[c][i];
                if (blk > 40) worst = std::max (worst, std::abs (y - 2 * y1[c] + y2[c]));
                y2[c] = y1[c]; y1[c] = y;
            }
    }
    return worst;
}

int main()
{
    const float ceiling = std::pow (10.0f, -3.2f / 20.0f);
    auto soft = run (0.0f, 0.2f, false), hot = run (9.0f, 0.2f, false), crazy = run (12.0f, 8.0f, false);
    std::printf ("drive 0: peak %.3f loud %.1f | drive 9: peak %.3f loud %.1f | overload: peak %.3f\n", soft.peak, soft.loud, hot.peak, hot.loud, crazy.peak);
    CHECK (soft.finite && hot.finite && crazy.finite, "finite");
    CHECK (hot.peak <= ceiling + 1e-4f && crazy.peak <= ceiling + 1e-4f, "ceiling");
    CHECK (hot.loud > soft.loud + 3.0f, "drive makes it louder");
    auto wideBass = run (3.0f, 0.2f, true);
    MasterDsp dummy; (void) dummy;
    std::printf ("side energy with a wide bass after WIDTH: %.2f\n", wideBass.sideLow);
    CHECK (wideBass.sideLow < 0.05 * 480 * 199, "bass below 120 Hz ends up mono");
    /* the assistant: a dull, bass-heavy, quiet mix should get less low end, more air and more drive */
    {
        MasterDsp d; d.prepare (48000);
        MasterParams p; MasterMeters m; MasterListen a; a.active = true;
        std::mt19937 rng (3); std::normal_distribution<float> nd (0, 1);
        std::vector<float> l (480), r (480); float lp = 0;
        for (int blk = 0; blk < 1000; ++blk)
        {
            for (int i = 0; i < 480; ++i)
            {
                const float t = (float) (blk * 480 + i) / 48000.0f;
                lp += 0.02f * (nd (rng) - lp);                                   /* dull: low-passed noise */
                l[i] = r[i] = 0.05f * (1.5f * std::sin (6.2831853f * 60.0f * t) + 2.0f * lp);
            }
            float* ch[2] = { l.data(), r.data() };
            d.process (ch, 2, 480, p, m, &a);
        }
        auto sug = suggestMaster (a, 4, -14.0f);
        std::printf ("assistant: low %.1f air %.1f dyn %.2f glue %.2f exc %.2f width %.2f drive %.1f (in %.1f LUFS, crest %.1f)\n",
                     sug.lowEnd, sug.air, sug.dynamics, sug.glue, sug.exciter, sug.width, sug.drive, sug.measuredLoud, sug.crestDb);
        CHECK (sug.air > 1.0f, "dull mix gets air");
        CHECK (sug.drive > 4.0f, "quiet mix gets drive");
        CHECK (sug.width > 1.15f, "mono mix gets opened up");
    }
    {
        const char* names[] = { "LOW END", "AIR", "DYNAMICS", "GLUE", "EXCITER", "WIDTH", "DRIVE", "CEILING",
                                "EQ on/off", "DYN on/off", "GLUE on/off", "EXC on/off", "WIDTH on/off" };
        const float lo[] = { -6, -6, 0, 0, 0, 0, 0, -12, 0, 0, 0, 0, 0 }, hi[] = { 6, 6, 1, 1, 1, 2, 12, -0.3f, 1, 1, 1, 1, 1 };
        for (int k = 0; k < 13; ++k)
        {
            const float still = std::max (roughness (k, lo[k], 0, false), roughness (k, hi[k], 0, false));
            const float moving = roughness (k, lo[k], hi[k], true);
            std::printf ("turn %-12s still %.5f moving %.5f\n", names[k], still, moving);
            char msg[64]; std::snprintf (msg, sizeof msg, "%s turned fast does not click", names[k]);
            CHECK (moving < std::max (0.004f, still * 2.0f), msg);
        }
    }
    if (fails == 0) std::printf ("master: all good\n");
    return fails ? 1 : 0;
}
