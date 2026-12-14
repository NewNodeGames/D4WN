/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
/* Tiles for the instruments (right zone), the way Arturia shows its instruments: each one its own colour and a
 * 2-3 character code (F1, DRO, HZR ...), a small sign for what it is, the name under it. */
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

/* the code on the tile, Arturia style: 2-3 characters that stay in the head */
inline String code (const String& nameIn)
{
    const String n = nameIn.toUpperCase();
    static const std::pair<const char*, const char*> table[] = {
        { "FR4NKY", "FR4" }, { "F1VE", "F1" }, { "DROHNE", "DRO" }, { "DOPPELKOPF", "DPK" }, { "BA-55", "55" },
        { "HERZRASEN", "HZR" }, { "DRUMFRUIT", "DF" }, { "HEXENKESSEL", "HXK" }, { "T000R", "T0" }, { "FRANZ", "FB" },
        { "COLLAPSE", "CLP" }, { "PROBLEM 12", "P12" }, { "PROBLEM 6", "P6" }, { "TREEGONE", "TG" }, { "SUPERLOVA", "SL" },
        { "PIPAPO", "PIP" }, { "HERRIN", "HRN" }, { "SÜDPOL", "1A" }, { "SUEDPOL", "1A" }, { "HOLZWEG", "HW" },
        { "U-BOOT", "UB" }, { "SAUNA", "SAU" }, { "4OSC", "4O" }, { "JEIN", "JN" }, { "DR34MLESS", "DR3" },
        { "SCHULTZ", "SZ" }, { "KIRRE", "KIR" }, { "MATRATZE", "MAT" }, { "SUPER GEMEIN", "SG" }, { "YR-1998", "YR" },
        { "UNFASSBAR", "UM" }, { "OASE", "OA" }, { "OBERB", "OB" }, { "KONSEQUENT", "K73" }, { "DURST", "DU" },
        { "SCH1T", "SH1" }, { "HARTERMIST", "HMT" }, { "CRUISE", "CRU" }, { "HOLYMOLY", "HMY" }, { "DAMPF", "DMP" },
        { "PILSNER", "P23" }, { "HD-0815", "HD" }, { "SOLARIUM", "SOL" }, { "DAUERWELLE", "DW" }, { "REEVES", "RV" },
        { "FIKH", "FIK" }, { "SAMPLER", "SMP" }, { "TIMEZONE", "TZ" }, { "SCHALL", "S&R" }, { "STR34M1X", "STR" },
    };
    for (auto& [k, c] : table) if (n.contains (k)) return c;
    /* anything else: the first letters of the first two words, or the first two letters */
    auto words = StringArray::fromTokens (n.upToFirstOccurrenceOf (" (", false, false), " -_", {});
    words.removeEmptyStrings();
    if (words.size() >= 2) return words[0].substring (0, 1) + words[1].substring (0, 1);
    return n.removeCharacters (" -_").substring (0, 2);
}

/* a tile: the instrument's colour, its code big, a small sign for what it is (keys, box, drums, cables) */
inline void draw (Graphics& g, Rectangle<float> r, const String& name, bool isDrum, bool hover)
{
    const auto lk = lookOf (name, isDrum);
    Colour acc (lk.accent);
    /* white-ish or black accents (BA-55, SUPERLOVA): the body colour carries the tile */
    if ((acc.getPerceivedBrightness() > 0.85f || acc.getPerceivedBrightness() < 0.2f) && Colour (lk.body).getPerceivedBrightness() > 0.3f) acc = Colour (lk.body);
    g.setColour (Colour (hover ? 0xff1c1f24 : 0xff121418));
    g.fillRoundedRectangle (r, 10.0f);
    g.setColour (hover ? acc.withAlpha (0.9f) : Colour (0x18ffffff));
    g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, hover ? 1.5f : 1.0f);

    auto sq = r.reduced (10).withTrimmedBottom (r.getHeight() * 0.24f);
    sq = sq.withSizeKeepingCentre (jmin (sq.getWidth(), sq.getHeight() * 1.25f), sq.getHeight());
    g.setGradientFill (ColourGradient (acc.brighter (0.15f), sq.getX(), sq.getY(), acc.darker (0.55f), sq.getRight(), sq.getBottom(), false));
    g.fillRoundedRectangle (sq, 8.0f);
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.16f), sq.getX(), sq.getY(), Colours::white.withAlpha (0.0f), sq.getX(), sq.getY() + sq.getHeight() * 0.55f, false));
    g.fillRoundedRectangle (sq, 8.0f);
    const bool light = acc.getPerceivedBrightness() > 0.62f;
    const Colour ink = light ? Colour (0xff101114) : Colours::white;

    /* the code */
    const auto c = code (name);
    theme::print (g, c, sq.reduced (6, 0).withTrimmedBottom (sq.getHeight() * 0.08f), Justification::centred,
                  jmin (sq.getHeight() * 0.46f, sq.getWidth() * (c.length() > 2 ? 0.30f : 0.40f)), ink);

    /* the sign, small in the corner */
    auto sign = sq.reduced (7).removeFromBottom (sq.getHeight() * 0.2f).removeFromRight (sq.getHeight() * 0.32f);
    g.setColour (ink.withAlpha (0.75f));
    switch (lk.kind)
    {
        case keys:
            for (int i = 0; i < 4; ++i) g.fillRect (sign.getX() + sign.getWidth() * i / 4.0f + 0.5f, sign.getY(), sign.getWidth() / 4.0f - 1.0f, sign.getHeight());
            g.setColour (acc.darker (0.5f));
            for (int i = 1; i < 4; ++i) if (i != 2) g.fillRect (sign.getX() + sign.getWidth() * i / 4.0f - sign.getWidth() / 14.0f, sign.getY(), sign.getWidth() / 7.0f, sign.getHeight() * 0.6f);
            break;
        case drums:
            for (int i = 0; i < 4; ++i)
                g.fillRoundedRectangle (sign.getX() + (i % 2) * sign.getWidth() / 2.0f + 0.5f, sign.getY() + (i / 2) * sign.getHeight() / 2.0f + 0.5f, sign.getWidth() / 2.0f - 1.5f, sign.getHeight() / 2.0f - 1.5f, 1.5f);
            break;
        case patch:
        {
            Path p; p.startNewSubPath (sign.getX(), sign.getY() + 2); p.cubicTo (sign.getX(), sign.getBottom() + 3, sign.getRight(), sign.getBottom() + 3, sign.getRight(), sign.getY() + 2);
            g.strokePath (p, PathStrokeType (2.0f, PathStrokeType::curved, PathStrokeType::rounded));
            break;
        }
        default:
        {
            const float d = jmin (sign.getWidth(), sign.getHeight());
            g.drawEllipse (sign.withSizeKeepingCentre (d, d).reduced (1), 1.6f);
            g.drawLine (sign.getCentreX(), sign.getCentreY(), sign.getCentreX(), sign.getCentreY() - d * 0.45f, 1.6f);
        }
    }

    /* the name under it */
    theme::print (g, shortName (name), r.withTop (sq.getBottom() + 2).reduced (6, 0).withTrimmedBottom (4), Justification::centred,
                  jmin (12.0f, r.getHeight() * 0.11f), hover ? theme::TEXT : theme::TEXT.withAlpha (0.8f));
}
}
