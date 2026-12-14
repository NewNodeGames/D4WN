/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
/* Icons for the instruments (right zone): not a shrunk screenshot, but a clear little picture of what it is -
 * a keyboard synth, a desktop box, a drum machine with pads, a patch synth with cables - in the instrument's own
 * colour with its name big on it, so it sticks (the way Arturia shows its instruments). */
#pragma once
#include "Theme.h"

namespace icons
{
enum Kind { keys, desk, drums, patch, other };

struct Look { Kind kind; uint32 body, accent; };

/* our instruments: their shape and colours; anything else gets a shape from its category and a colour from its name */
inline Look lookOf (const String& nameIn, bool isDrum)
{
    const String n = nameIn.toUpperCase();
    struct E { const char* key; Kind k; uint32 body, accent; };
    static const E table[] = {
        { "HERZRASEN", drums, 0xff1d1f24, 0xffff4d4d }, { "DRUMFRUIT", drums, 0xff2b2f35, 0xffff8a1f },
        { "HEXENKESSEL", drums, 0xff1a1a1a, 0xffffd400 }, { "HD-0815", drums, 0xff15171a, 0xffe8e8e8 },
        { "PILSNER", patch, 0xff202326, 0xfff2c14e }, { "T000R", drums, 0xff2a2a2d, 0xffff6a00 },
        { "COLLAPSE", drums, 0xff101418, 0xff5de8e0 }, { "FRANZ", drums, 0xff2c3138, 0xff9ad04a },
        { "DAUERWELLE", drums, 0xff1b1430, 0xffff3cac }, { "DAMPF", patch, 0xff23262a, 0xffc0c4c8 },
        { "PROBLEM 6", keys, 0xff1c1c1e, 0xffd84a3a }, { "PROBLEM 12", keys, 0xff161618, 0xffffb000 },
        { "REEVES", keys, 0xff19191b, 0xffff3b30 }, { "F1VE", keys, 0xff2d5ca8, 0xff00d4ff },
        { "TREEGONE", keys, 0xff121214, 0xffd8c49a }, { "OBERB", keys, 0xff1d2026, 0xff3fa0ff },
        { "SUPER GEMEIN", keys, 0xff202022, 0xffff2f6d }, { "HERRIN", desk, 0xff0e0e0e, 0xffc81e1e },
        { "SUPERLOVA", desk, 0xffb8d43a, 0xff1a1a1a }, { "PIPAPO", desk, 0xff1f2e5a, 0xff9fd3ff },
        { "KONSEQUENT", keys, 0xff1a1a1a, 0xff8b5a2b }, { "MATRATZE", patch, 0xff1b1b1d, 0xff8b5a2b },
        { "CRUISE", keys, 0xff262a2f, 0xffffc857 }, { "OASE", keys, 0xff2a2d33, 0xff2fd0a0 },
        { "DURST", keys, 0xff15151a, 0xff7a5cff }, { "JEIN", desk, 0xff1f2124, 0xff3dd6ff },
        { "YR-1998", desk, 0xff3a3d44, 0xffff5a1f }, { "SCH1T", keys, 0xff141414, 0xff4cff6a },
        { "UNFASSBAR", desk, 0xff1a1c20, 0xff00e0ff }, { "DR34MLESS", desk, 0xff141418, 0xff4a7dff },
        { "KIRRE", desk, 0xff1b1d22, 0xffff9500 }, { "SCHULTZ", desk, 0xff23252a, 0xffff4040 },
        { "SÜDPOL", keys, 0xffb3261e, 0xfff0f0f0 }, { "SUEDPOL", keys, 0xffb3261e, 0xfff0f0f0 },
        { "HOLYMOLY", keys, 0xff1d1f24, 0xff9b59ff }, { "HARTERMIST", desk, 0xff2b2f36, 0xffff4d2e },
        { "DOPPELKOPF", desk, 0xff26292e, 0xffffd34d }, { "HOLZWEG", patch, 0xff2a2a2a, 0xffb07a45 },
        { "U-BOOT", patch, 0xff262626, 0xff4fc3f7 }, { "SAUNA", patch, 0xff2b211a, 0xffff7043 },
        { "DROHNE", desk, 0xff191b1f, 0xffb388ff }, { "SOLARIUM", desk, 0xff1e1f22, 0xffffb300 },
        { "FIKH", desk, 0xff0d0d0f, 0xffff1a1a }, { "BA-55", desk, 0xffd9d9d9, 0xffff3b30 },
        { "FR4NKY", patch, 0xff1d2a1d, 0xff7cff4f }, { "4OSC", desk, 0xff23262b, 0xff00d4ff },
        { "SAMPLER", drums, 0xff23262b, 0xffff4d6d },
    };
    for (auto& e : table) if (n.contains (e.key)) return { e.k, e.body, e.accent };
    const auto h = (uint32) n.hashCode();
    return { isDrum ? drums : desk, 0xff1f2226, Colour::fromHSV ((float) (h % 360) / 360.0f, 0.65f, 0.95f, 1.0f).getARGB() };
}

/* the short name printed on the tile: the first word, up to 10 letters */
inline String shortName (const String& n)
{
    auto s = n.toUpperCase().upToFirstOccurrenceOf (" (", false, false);
    return s.length() > 16 ? s.substring (0, 15) : s;
}

inline void draw (Graphics& g, Rectangle<float> r, const String& name, bool isDrum, bool hover)
{
    const auto lk = lookOf (name, isDrum);
    const Colour body (lk.body), acc (lk.accent);
    /* the tile */
    g.setColour (Colour (hover ? 0xff1c1f24 : 0xff121418));
    g.fillRoundedRectangle (r, 10.0f);
    g.setColour (hover ? acc.withAlpha (0.8f) : Colour (0x18ffffff));
    g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, hover ? 1.5f : 1.0f);

    /* the picture: the top part of the tile */
    auto pic = r.reduced (12, 10).withTrimmedBottom (r.getHeight() * 0.32f);
    const float w = pic.getWidth(), h = pic.getHeight();
    auto dev = pic.withSizeKeepingCentre (w, h * 0.78f);
    const bool lightBody = body.getPerceivedBrightness() > 0.55f;
    const Colour mark = lightBody ? Colour (0xff1a1a1a) : Colours::white.withAlpha (0.85f);

    auto knobRow = [&] (Rectangle<float> row, int n)
    {
        const float d = jmin (row.getHeight(), row.getWidth() / (float) n * 0.7f);
        for (int i = 0; i < n; ++i)
        {
            const float cx = row.getX() + row.getWidth() * ((float) i + 0.5f) / (float) n;
            g.setColour (Colour (0xff0b0c0e)); g.fillEllipse (cx - d / 2, row.getCentreY() - d / 2, d, d);
            g.setColour (i == 1 ? acc : mark.withAlpha (0.6f));
            g.drawLine (cx, row.getCentreY(), cx + d * 0.32f, row.getCentreY() - d * 0.32f, 1.4f);
        }
    };

    g.setColour (Colour (0x55000000));
    switch (lk.kind)
    {
        case keys:
        {
            auto box = dev.withTrimmedTop (h * 0.05f);
            g.fillRoundedRectangle (box.translated (0, 3), 5.0f);
            g.setColour (body); g.fillRoundedRectangle (box, 5.0f);
            auto top = box.reduced (6, 5).removeFromTop (box.getHeight() * 0.42f);
            knobRow (top.withTrimmedLeft (top.getWidth() * 0.12f), 6);
            g.setColour (acc); g.fillRoundedRectangle (top.withWidth (top.getWidth() * 0.09f).reduced (0, 3), 1.5f);   /* a lit display */
            auto kb = box.reduced (5, 4).removeFromBottom (box.getHeight() * 0.42f);
            g.setColour (Colour (0xfff2f0ea)); g.fillRect (kb);
            const int nk = 14;
            g.setColour (Colour (0xff555555));
            for (int i = 1; i < nk; ++i) g.drawVerticalLine ((int) (kb.getX() + kb.getWidth() * (float) i / nk), kb.getY(), kb.getBottom());
            g.setColour (Colour (0xff141414));
            for (int i = 0; i < nk - 1; ++i)
                if (i % 7 != 2 && i % 7 != 6)
                    g.fillRect (kb.getX() + kb.getWidth() * ((float) i + 0.68f) / nk, kb.getY(), kb.getWidth() / nk * 0.64f, kb.getHeight() * 0.6f);
            break;
        }
        case desk:
        {
            auto box = dev.reduced (w * 0.08f, 0);
            g.fillRoundedRectangle (box.translated (0, 3), 6.0f);
            g.setColour (body); g.fillRoundedRectangle (box, 6.0f);
            g.setColour (body.brighter (0.25f)); g.drawRoundedRectangle (box.reduced (0.5f), 6.0f, 1.0f);
            auto in = box.reduced (8, 7);
            knobRow (in.removeFromTop (in.getHeight() / 3), 5);
            knobRow (in.removeFromTop (in.getHeight() / 2), 5);
            g.setColour (acc);
            for (int i = 0; i < 5; ++i) g.fillEllipse (in.getX() + in.getWidth() * ((float) i + 0.5f) / 5 - 2, in.getCentreY() - 2, 4, 4);
            break;
        }
        case drums:
        {
            auto box = dev.reduced (w * 0.05f, 0);
            g.fillRoundedRectangle (box.translated (0, 3), 6.0f);
            g.setColour (body); g.fillRoundedRectangle (box, 6.0f);
            auto in = box.reduced (7, 6);
            knobRow (in.removeFromTop (in.getHeight() * 0.3f), 6);
            in.removeFromTop (3);
            /* 2 x 8 pads, some lit */
            const int cols = 8, rows = 2;
            const float pw = in.getWidth() / cols, ph = in.getHeight() / rows;
            for (int y = 0; y < rows; ++y)
                for (int x = 0; x < cols; ++x)
                {
                    const bool lit = (x + y * 3) % 4 == 0;
                    g.setColour (lit ? acc : Colour (0xff3a3d42));
                    g.fillRoundedRectangle (in.getX() + (float) x * pw + 1.5f, in.getY() + (float) y * ph + 1.5f, pw - 3, ph - 3, 2.0f);
                }
            break;
        }
        case patch:
        case other:
        {
            auto box = dev.reduced (w * 0.1f, 0);
            g.fillRoundedRectangle (box.translated (0, 3), 5.0f);
            g.setColour (body); g.fillRoundedRectangle (box, 5.0f);
            auto in = box.reduced (7, 6);
            auto jacks = in.removeFromRight (in.getWidth() * 0.32f);
            knobRow (in.removeFromTop (in.getHeight() / 2), 3);
            knobRow (in, 3);
            Array<Point<float>> js;
            for (int y = 0; y < 3; ++y) for (int x = 0; x < 2; ++x)
                js.add ({ jacks.getX() + jacks.getWidth() * (0.25f + 0.5f * (float) x), jacks.getY() + jacks.getHeight() * (0.18f + 0.32f * (float) y) });
            for (auto p : js) { g.setColour (Colour (0xff0a0a0a)); g.fillEllipse (p.x - 3.5f, p.y - 3.5f, 7, 7); }
            /* two cables */
            for (int c = 0; c < 2; ++c)
            {
                auto a = js[c * 2], b = js[5 - c * 3];
                Path p; p.startNewSubPath (a); p.cubicTo (a.translated (-14, 18), b.translated (-18, 14), b);
                g.setColour (c == 0 ? acc : acc.withRotatedHue (0.45f));
                g.strokePath (p, PathStrokeType (2.2f, PathStrokeType::curved, PathStrokeType::rounded));
            }
            break;
        }
    }

    /* the name, big */
    auto label = r.withTop (r.getBottom() - r.getHeight() * 0.32f).reduced (8, 2);
    const auto sn = shortName (name);
    theme::print (g, sn, label.withTrimmedBottom (label.getHeight() * 0.35f), Justification::centred, sn.length() > 11 ? 11.0f : 13.5f, Colours::white);
    g.setColour (acc);
    g.fillRoundedRectangle (label.getCentreX() - 12, label.getBottom() - label.getHeight() * 0.25f, 24, 2.5f, 1.2f);
}
}
