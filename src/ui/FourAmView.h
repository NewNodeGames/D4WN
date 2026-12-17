/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
/* 4AM's own panel in the lower zone: a night-city screen (Blade Runner meets phonk) with worn neon lines, flickering
 * segments, scratches and grain. Two skins: CYAN and PURPLE. Everything on one page: MACROS, OSC A | OSC B, FILTER,
 * PHONK | AFRO, ENVELOPES, LO-FI | DREAMCORE, CHOP | GLITCHPOP, FX.
 * Drawn on a 1600 x 640 design and scaled to the zone. The still parts (frames, labels, the city, grain) are drawn once
 * into an image; only knobs and displays are drawn on change. The wear is random but fixed per element, as no two
 * knobs on a real panel are alike. */
#pragma once
#include "../FourAmPlugin.h"
#include "Theme.h"

class FourAmView : public Component, private Timer
{
public:
    explicit FourAmView (FourAmPlugin& plug) : p (&plug)
    {
        skin = skinFile().loadFileAsString().getIntValue() == 1 ? 1 : 0;
        lastPreset = p->presetName();   /* (the glitch is for a change, not for opening) */
        build();
        startTimerHz (30);
        setWantsKeyboardFocus (false);
    }

    void resized() override { cache = {}; }
    void paint (Graphics& g) override
    {
        using namespace fouram;
        const float sc = scale();
        const auto off = offset (sc);
        if (cache.isNull() || cacheScale != sc) renderStill (sc);
        g.fillAll (Colours::black);
        g.drawImageAt (cache, (int) off.x, (int) off.y);
        g.saveState();
        g.addTransform (AffineTransform::scale (sc).translated (off));
        drawLive (g);
        g.restoreState();
        if (glitchT > 0) glitchOverlay (g);
    }

    void mouseDown (const MouseEvent& e) override
    {
        const auto d = toDesign (e.position);
        drag = -1;
        for (int i = 0; i < (int) ctls.size(); ++i)
            if (ctls[(size_t) i].hit.contains (d)) { click (i, d, e); return; }
    }
    void mouseDrag (const MouseEvent& e) override
    {
        if (drag < 0) return;
        auto& c = ctls[(size_t) drag];
        auto* prm = param (c.par);
        const auto& in = fouram::info (c.par);
        const float span = e.mods.isShiftDown() ? 900.0f : 220.0f;
        const float v = jlimit (0.0f, 1.0f, dragStart - (float) e.getDistanceFromDragStartY() / span);
        prm->setParameter (in.lo + v * (in.hi - in.lo), sendNotification);
    }
    void mouseUp (const MouseEvent&) override { if (drag >= 0) if (auto* prm = param (ctls[(size_t) drag].par)) prm->parameterChangeGestureEnd(); drag = -1; }
    void mouseDoubleClick (const MouseEvent& e) override
    {
        const auto d = toDesign (e.position);
        for (auto& c : ctls)
            if (c.kind == Knob && c.hit.contains (d)) { param (c.par)->setParameter (fouram::info (c.par).def, sendNotification); return; }
    }
    void mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w) override
    {
        const auto d = toDesign (e.position);
        for (auto& c : ctls)
            if (c.kind == Knob && c.hit.contains (d))
            {
                const auto& in = fouram::info (c.par);
                auto* prm = param (c.par);
                const float v = jlimit (0.0f, 1.0f, norm (c.par) + w.deltaY * 0.08f);
                prm->setParameter (in.lo + v * (in.hi - in.lo), sendNotification);
                return;
            }
    }
    void mouseMove (const MouseEvent& e) override
    {
        const auto d = toDesign (e.position);
        int h = -1;
        for (int i = 0; i < (int) ctls.size(); ++i) if (ctls[(size_t) i].kind == Knob && ctls[(size_t) i].hit.contains (d)) h = i;
        if (h != hover) { hover = h; repaint(); }
    }
    void mouseExit (const MouseEvent&) override { hover = -1; repaint(); }

    static File skinFile() { return d4wnHome().getChildFile ("4am-skin.txt"); }

private:
    enum Kind { Knob, Big, Choice, Pattern, Preset, PrevNext, Save, SkinBtn, EngineBtn, Card, EngLabel };
    struct Ctl { Kind kind; int par; Rectangle<float> hit; float r = 0; int value = 0; String label; bool acc = false; };
    FourAmPlugin* p;
    te::Plugin::Ptr keep { p };   /* (after p: members start in this order) */
    std::vector<Ctl> ctls;
    Image cache; float cacheScale = 0;
    int skin = 0, drag = -1, hover = -1, glitchT = 0;
    float dragStart = 0;
    std::vector<float> lastVals;
    String lastPreset;
    int lastPattern = -1;

    static constexpr float DW = 1600, DH = 640;
    float scale() const { return jmax (0.2f, jmin ((float) getWidth() / DW, (float) getHeight() / DH)); }
    Point<float> offset (float sc) const { return { std::round (((float) getWidth() - DW * sc) * 0.5f), std::round (((float) getHeight() - DH * sc) * 0.5f) }; }
    Point<float> toDesign (Point<float> q) const { const float sc = scale(); return (q - offset (sc)) / sc; }

    /* ------------------------------------------------------------------------------------- colours --- */
    Colour ON() const   { return skin == 0 ? Colour (0xff19f2ff) : Colour (0xffff2a4f); }
    Colour ACC() const  { return skin == 0 ? Colour (0xffff2a4f) : Colour (0xffb45cff); }
    Colour LEG() const  { return skin == 0 ? Colour (0xffbff6ff) : Colour (0xfff4c8d6); }
    Colour OFF() const  { return ON().withAlpha (0.09f); }

    te::AutomatableParameter* param (int k) const { return p->params[k].get(); }
    float val (int k) const { return param (k)->getCurrentValue(); }
    float norm (int k) const { const auto& in = fouram::info (k); return (val (k) - in.lo) / (in.hi - in.lo); }
    int choice (int k) const { return roundToInt (val (k)); }

    /* ------------------------------------------------------------------------------------- layout --- */
    struct Sec { Rectangle<float> r; const char* name; };
    static const std::vector<Sec>& sections()
    {
        static const std::vector<Sec> s = {
            { { 20, 92, 470, 250 }, "MACROS" }, { { 500, 92, 350, 250 }, "OSC A  |  OSC B" }, { { 860, 92, 350, 250 }, "FILTER" },
            { { 1220, 92, 360, 250 }, "PHONK  |  AFRO" }, { { 20, 352, 390, 268 }, "ENVELOPES" }, { { 420, 352, 390, 268 }, "LO-FI  |  DREAMCORE" },
            { { 820, 352, 370, 268 }, "CHOP  |  GLITCHPOP" }, { { 1200, 352, 380, 268 }, "FX" } };
        return s;
    }
    void knob (int par, float x, float y, float r, const String& label, bool acc = false, Kind k = Knob)
    {
        ctls.push_back ({ k, par, Rectangle<float> (x - r - 6, y - r - 6, r * 2 + 12, r * 2 + 30), r, 0, label, acc });
    }
    void choiceRow (int par, float x, float y, float w, float h, std::initializer_list<const char*> names)
    {
        int i = 0;
        const float bw = w / (float) names.size();
        for (auto* n : names) { ctls.push_back ({ Choice, par, { x + i * bw + 2, y, bw - 4, h }, 0, i, n }); ++i; }
    }
    void build()
    {
        using namespace fouram;
        ctls.clear();
        /* header */
        ctls.push_back ({ PrevNext, -1, { 520, 24, 34, 52 }, 0, -1, "<" });
        ctls.push_back ({ Preset, -1, { 556, 24, 488, 52 }, 0, 0, "" });
        ctls.push_back ({ PrevNext, -1, { 1046, 24, 34, 52 }, 0, 1, ">" });
        choiceRow (VMODE, 1108, 30, 246, 34, { "POLY", "MONO", "LEGATO" });
        ctls.push_back ({ SkinBtn, -1, { 1372, 30, 110, 34 }, 0, 0, "" });
        ctls.push_back ({ Save, -1, { 1496, 30, 84, 34 }, 0, 0, "SAVE" });
        /* MACROS */
        const char* mac[] = { "TONE", "MOTION", "SPACE", "DIRT" };
        for (int i = 0; i < 4; ++i) knob (TONE + i, 80 + i * 113, 205, 44, mac[i], i % 2 == 1, Big);
        /* OSC A | OSC B */
        ctls.push_back ({ EngLabel, OSCA, { 520, 204, 150, 22 }, 0, 0, "OSC A" });   /* click: the next engine, right-click: the one before */
        ctls.push_back ({ EngLabel, OSCB, { 688, 204, 150, 22 }, 0, 0, "OSC B" });
        const int oscK[] = { SHAPE, DETUNE, BTUNE, MIX, PMENV, PMOSC };
        const char* oscN[] = { "SHAPE", "DETUNE", "B TUNE", "A / B", "PM ENV", "PM B" };
        for (int i = 0; i < 6; ++i) knob (oscK[i], 538 + i * 55, 262, 18, oscN[i], i >= 2 && i < 4);
        /* FILTER */
        choiceRow (FILTER, 878, 228, 314, 22, { "CRUISE", "K-73", "PROB-6", "OB-SEM" });
        const int fK[] = { CUTOFF, RESO, ENVAMT, FDRIVE, FMODE };
        const char* fN[] = { "CUTOFF", "RESO", "ENV", "DRIVE", "MODE" };
        for (int i = 0; i < 5; ++i) knob (fK[i], 902 + i * 66, 290, 18, fN[i], i == 2);
        /* PHONK | AFRO */
        ctls.push_back ({ Card, GLIDE, { 1240, 122, 320, 46 }, 0, 0, "808 GLIDE" });
        ctls.push_back ({ Card, OSCA, { 1240, 174, 320, 46 }, 0, 3, "COWBELL" });
        ctls.push_back ({ Card, OSCA, { 1240, 226, 320, 46 }, 0, 4, "LOG DRUM" });
        ctls.push_back ({ Card, CLIP, { 1240, 278, 320, 46 }, 0, 0, "CLIPPER" });
        /* ENVELOPES */
        const char* adsr[] = { "A", "D", "S", "R" };
        for (int i = 0; i < 4; ++i) knob (FATT + i, 62 + i * 42, 548, 14, adsr[i]);
        for (int i = 0; i < 4; ++i) knob (AATT + i, 247 + i * 42, 548, 14, adsr[i], true);
        /* LO-FI | DREAMCORE */
        const char* lf[] = { "WOBBLE", "CRUSH", "SHIMMER", "HAZE" };
        const int lfK[] = { WOBBLE, CRUSH, SHIMMER, HAZE };
        for (int i = 0; i < 4; ++i) knob (lfK[i], 482 + i * 88, 435, 28, lf[i], i == 1 || i == 3);
        /* CHOP | GLITCHPOP */
        ctls.push_back ({ Pattern, -1, { 850, 400, 336, 34 }, 0, 0, "" });
        const char* cg[] = { "CHOP", "GLITCH", "PITCH", "FORMANT" };
        const int cgK[] = { CHOP, GLITCH, PSTEP, FORMANT };
        for (int i = 0; i < 4; ++i) knob (cgK[i], 873 + i * 85, 500, 24, cg[i], i % 2 == 1);
        choiceRow (CRATE, 840, 582, 340, 24, { "1/8", "1/16", "1/32", "TRIP" });
        /* FX */
        const char* fxN[] = { "DRIVE", "CHORUS", "DELAY", "HALL", "PUMP", "WIDTH" };
        const int fxK[] = { DRIVE, CHORUS, DELAY, HALL, PUMP, SPREAD };
        for (int i = 0; i < 6; ++i) knob (fxK[i], 1272 + (i % 3) * 118, 400 + (i / 3) * 92, 26, fxN[i], i % 2 == 1);
        knob (HSIZE, 1240, 582, 10, "H.SIZE"); knob (VOLUME, 1294, 582, 10, "VOL", true); knob (VELO, 1348, 582, 10, "VELO");
        choiceRow (DTIME, 1380, 588, 186, 20, { "1/16", "1/8", "1/8D", "1/4", "1/4D" });
    }

    void click (int i, Point<float> d, const MouseEvent& e)
    {
        auto& c = ctls[(size_t) i];
        switch (c.kind)
        {
            case Knob: case Big:
                drag = i; dragStart = norm (c.par);
                if (auto* prm = param (c.par)) prm->parameterChangeGestureBegin();
                if (e.mods.isPopupMenu()) { drag = -1; param (c.par)->setParameter (fouram::info (c.par).def, sendNotification); }
                break;
            case EngLabel:
            {
                const int n = fouram::info (c.par).choices;
                param (c.par)->setParameter ((float) ((choice (c.par) + (e.mods.isPopupMenu() ? n - 1 : 1)) % n), sendNotification);
                break;
            }
            case Card:
                if (c.par == fouram::OSCA) param (fouram::OSCA)->setParameter (choice (fouram::OSCA) == c.value ? 1.0f : (float) c.value, sendNotification);
                else
                {
                    const bool glide = c.par == fouram::GLIDE;
                    const bool on = val (c.par) > 0.001f && (! glide || choice (fouram::VMODE) > 0);
                    if (d.x > c.hit.getRight() - 64 && on) { drag = i; dragStart = norm (c.par); break; }   /* the amount: drag the number */
                    if (glide) param (fouram::VMODE)->setParameter (on ? 0.0f : 2.0f, sendNotification);
                    param (c.par)->setParameter (on ? 0.0f : (glide ? 0.35f : 0.4f), sendNotification);
                }
                break;
            case Choice: case EngineBtn:
                param (c.par)->setParameter ((float) c.value, sendNotification);
                if (c.kind == EngineBtn && choice (fouram::OSCA) == c.value) {}
                break;
            case Pattern:
            {
                const int s = jlimit (0, 15, (int) ((d.x - c.hit.getX()) / (c.hit.getWidth() / 16.0f)));
                p->setChopPattern (p->chopPattern() ^ (1 << (15 - s)));
                break;
            }
            case Preset: p->presetMenu (this); break;
            case PrevNext: p->stepPreset (c.value == 0 ? -1 : 1); break;
            case Save: p->saveAs(); break;
            case SkinBtn:
                skin = 1 - skin;
                skinFile().getParentDirectory().createDirectory();
                skinFile().replaceWithText (String (skin));
                cache = {};
                break;
        }
        repaint();
    }

    void timerCallback() override
    {
        bool changed = false;
        if ((int) lastVals.size() != fouram::NPAR) { lastVals.assign (fouram::NPAR, -1e9f); changed = true; }
        for (int k = 0; k < fouram::NPAR; ++k) if (val (k) != lastVals[(size_t) k]) { lastVals[(size_t) k] = val (k); changed = true; }
        if (p->presetName() != lastPreset) { lastPreset = p->presetName(); glitchT = 8; changed = true; }
        if (p->chopPattern() != lastPattern) { lastPattern = p->chopPattern(); changed = true; }
        if (glitchT > 0) { --glitchT; changed = true; }
        if (val (fouram::WOBBLE) > 0.001f) changed = true;   /* the PITCH DRIFT line moves */
        if (changed) repaint();
    }

    /* ---------------------------------------------------------------------------------- the worn line --- */
    /* a neon line that has seen nights: it wobbles a little, runs uneven, drops out here and there and has a faint
       ghost beside it (the VHS colour shift). Seeded by the line's place: the same every time it is drawn. */
    static void worn (Graphics& g, const std::vector<Point<float>>& pts, Colour c, float w, int seed)
    {
        if (pts.size() < 2) return;
        Random rnd (seed);
        std::vector<Point<float>> out;
        for (size_t i = 0; i + 1 < pts.size(); ++i)
        {
            const auto a = pts[i], b = pts[i + 1];
            const int n = jmax (1, (int) (a.getDistanceFrom (b) / 3.0f));
            for (int k = 0; k < n; ++k) out.push_back (a + (b - a) * ((float) k / (float) n));
        }
        out.push_back (pts.back());
        for (int ghost = 0; ghost < 2; ++ghost)
        {
            const float dx = ghost == 0 ? 1.6f : 0.0f, dy = ghost == 0 ? 0.8f : 0.0f, a = ghost == 0 ? 0.33f : 1.0f, wm = ghost == 0 ? 0.7f : 1.0f;
            size_t i = 0;
            while (i + 1 < out.size())
            {
                const int run = 3 + rnd.nextInt (12);
                if (rnd.nextFloat() < 0.09f) { i += (size_t) (1 + rnd.nextInt (3)); continue; }
                Path pp;
                for (size_t k = i; k < jmin (out.size(), i + (size_t) run + 1); ++k)
                {
                    const float j = w * 0.35f;
                    const Point<float> q (out[k].x + dx + rnd.nextFloat() * 2 * j - j, out[k].y + dy + rnd.nextFloat() * 2 * j - j);
                    if (k == i) pp.startNewSubPath (q); else pp.lineTo (q);
                }
                g.setColour (c.withMultipliedAlpha (a * (0.55f + 0.45f * rnd.nextFloat())));
                g.strokePath (pp, PathStrokeType (w * wm * (0.7f + 0.55f * rnd.nextFloat()), PathStrokeType::curved, PathStrokeType::rounded));
                i += (size_t) run;
            }
        }
    }
    static Path chamferPath (Rectangle<float> r, float c)
    {
        Path pp;
        pp.startNewSubPath (r.getX() + c, r.getY()); pp.lineTo (r.getRight(), r.getY()); pp.lineTo (r.getRight(), r.getBottom() - c);
        pp.lineTo (r.getRight() - c, r.getBottom()); pp.lineTo (r.getX(), r.getBottom()); pp.lineTo (r.getX(), r.getY() + c); pp.closeSubPath();
        return pp;
    }
    static std::vector<Point<float>> chamferPts (Rectangle<float> r, float c)
    {
        return { { r.getX() + c, r.getY() }, { r.getRight(), r.getY() }, { r.getRight(), r.getBottom() - c }, { r.getRight() - c, r.getBottom() },
                 { r.getX(), r.getBottom() }, { r.getX(), r.getY() + c }, { r.getX() + c, r.getY() } };
    }
    void poster (Graphics& g, const String& s, Rectangle<float> r, float size, Colour c, Justification j = Justification::centredLeft, float spacing = 1.5f) const
    {
        g.setColour (c);
        g.setFont (theme::poster (size).withExtraKerningFactor (spacing / size));
        g.drawText (s, r, j, false);
    }
    void text (Graphics& g, const String& s, Rectangle<float> r, float size, Colour c, Justification j = Justification::centred, bool bold = true) const
    {
        g.setColour (c);
        g.setFont (theme::font (size, bold));
        g.drawText (s, r, j, false);
    }

    /* ------------------------------------------------------------------------------- the still layer --- */
    void renderStill (float sc)
    {
        cacheScale = sc;
        const int w = jmax (1, (int) std::ceil (DW * sc)), h = jmax (1, (int) std::ceil (DH * sc));
        cache = Image (Image::RGB, w, h, true);
        Graphics g (cache);
        g.addTransform (AffineTransform::scale (sc));
        const Colour bgTop = skin == 0 ? Colour (0xff06101a) : Colour (0xff120614), bgBot = skin == 0 ? Colour (0xff030509) : Colour (0xff050205);
        g.setGradientFill (ColourGradient (bgTop, 0, 0, bgBot, 0, DH, false));
        g.fillRect (0.0f, 0.0f, DW, DH);
        /* the city behind the glass */
        Random rnd (7);
        g.setColour ((skin == 0 ? Colour (0xff0a2030) : Colour (0xff2a0a2e)).withAlpha (0.6f));
        for (float x = 0; x < DW;) { const float bw = 30.0f + rnd.nextFloat() * 60.0f, bh = 60.0f + rnd.nextFloat() * 160.0f; g.fillRect (x, DH - bh, bw - 4, bh); x += bw; }
        for (int i = 0; i < 60; ++i) { g.setColour (ACC().withAlpha (0.15f + 0.2f * rnd.nextFloat())); g.fillRect (rnd.nextFloat() * DW, DH - 20.0f - rnd.nextFloat() * 150.0f, 2.0f, 2.0f); }   /* windows lit */
        /* the panels */
        int seed = 100;
        for (auto& s : sections())
        {
            g.setColour ((skin == 0 ? Colour (0xff03070b) : Colour (0xff0a030b)).withAlpha (0.86f));
            g.fillPath (chamferPath (s.r, 14));
            worn (g, chamferPts (s.r, 14), ON().withAlpha (0.55f), 1.7f, ++seed);
            g.setColour (ACC()); g.fillRect (s.r.getX(), s.r.getY(), 6.0f, 26.0f);
            poster (g, s.name, { s.r.getX() + 16, s.r.getY() + 3, 300, 22 }, 17.0f, LEG());
        }
        /* the logo: chrome with a thin neon edge */
        {
            GlyphArrangement ga; ga.addLineOfText (theme::poster (104.0f).withExtraKerningFactor (0.02f), "4AM", 24.0f, 84.0f);
            Path lp; ga.createPath (lp);
            ColourGradient cg (Colours::white, 0, 14, Colour (0xfff2b8d8), 0, 82, false);
            cg.addColour (0.48, Colour (0xffb8b8cc)); cg.addColour (0.52, Colour (0xff40323c));
            g.setGradientFill (cg); g.fillPath (lp);
            g.setColour (ACC()); g.strokePath (lp, PathStrokeType (1.4f));
        }
        poster (g, "DRIFT  .  PHONK  .  NIGHT", { 186, 30, 330, 22 }, 17.0f, ACC(), Justification::centredLeft, 1.8f);
        text (g, "D4WN // EST. 2026", { 186, 54, 320, 18 }, 11.5f, LEG(), Justification::centredLeft);
        /* labels that never change */
        text (g, "FILTER ENV", { 40, 498, 170, 16 }, 11.0f, LEG()); text (g, "AMP ENV", { 225, 498, 170, 16 }, 11.0f, LEG());
        text (g, "PITCH DRIFT", { 440, 594, 350, 16 }, 10.0f, LEG());
        text (g, "CHOP PATTERN  -  click a step", { 850, 380, 336, 16 }, 10.5f, LEG(), Justification::centredLeft);
        text (g, "DELAY TIME", { 1380, 572, 186, 14 }, 9.0f, LEG());
        const char* sub[] = { "tape wow & flutter", "bits and rate", "octave-up hall", "VHS: soft top, hiss" };
        for (int i = 0; i < 4; ++i) text (g, sub[i], { 482.0f + i * 88 - 44, 492, 88, 14 }, 8.5f, OFF().withAlpha (0.9f).brighter (1.2f), Justification::centred, false);
        /* scratches and grime on the glass, grain over everything */
        Random sr (31);
        for (int i = 0; i < 140; ++i)
        {
            const float x = sr.nextFloat() * DW, y = sr.nextFloat() * DH, l = 8.0f + sr.nextFloat() * 80.0f, a = sr.nextFloat() - 0.5f;
            g.setColour (Colours::white.withAlpha (0.025f + 0.06f * sr.nextFloat()));
            g.drawLine (x, y, x + l * std::cos (a), y + l * std::sin (a), 0.4f + 0.6f * sr.nextFloat());
        }
        for (int i = 0; i < 3; ++i) { g.setColour (Colours::white.withAlpha (0.05f)); g.fillRect (0.0f, 100.0f + sr.nextFloat() * (DH - 160), DW, 2.0f + sr.nextFloat() * 4.0f); }   /* VHS tracking bars */
        Image::BitmapData bd (cache, Image::BitmapData::readWrite);
        Random nr (5);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
            {
                const int n = nr.nextInt (28) - 10;
                if (n <= 0) continue;
                auto px = bd.getPixelColour (x, y);
                bd.setPixelColour (x, y, Colour ((uint8) jmin (255, px.getRed() + n), (uint8) jmin (255, px.getGreen() + n), (uint8) jmin (255, px.getBlue() + n)));
            }
        /* the VHS colour shift: red a pixel or two right, blue left */
        const int sh = jmax (1, roundToInt (1.6f * sc));
        for (int y = 0; y < h; ++y)
        {
            for (int x = w - 1; x >= sh; --x) { auto a = bd.getPixelColour (x, y), b = bd.getPixelColour (x - sh, y); bd.setPixelColour (x, y, Colour (b.getRed(), a.getGreen(), a.getBlue())); }
            for (int x = 0; x < w - sh; ++x) { auto a = bd.getPixelColour (x, y), b = bd.getPixelColour (x + sh, y); bd.setPixelColour (x, y, Colour (a.getRed(), a.getGreen(), b.getBlue())); }
        }
    }

    /* ------------------------------------------------------------------------------- the live layer --- */
    void ring (Graphics& g, Point<float> c, float r, float v, Colour on, int segs, float th, int seed) const
    {
        Random rnd (seed);
        const float a0 = MathConstants<float>::pi * 0.75f, a1 = MathConstants<float>::pi * 2.25f;
        for (int i = 0; i < segs; ++i)
        {
            const float t = (float) i / (float) (segs - 1), a = a0 + (a1 - a0) * t, da = (a1 - a0) / (float) segs * 0.32f;
            const bool lit = t <= v + 1e-4f;
            const float flick = lit ? (std::array<float, 6> { 1, 1, 1, 0.85f, 0.6f, 0.38f })[(size_t) rnd.nextInt (6)] : 1.0f;
            const float jr = rnd.nextFloat() * 1.6f - 0.8f;
            Path s; s.addCentredArc (c.x, c.y, r + jr, r + jr, 0, a - da + MathConstants<float>::halfPi, a + da + MathConstants<float>::halfPi, true);
            if (lit) { g.setColour (on.withMultipliedAlpha (0.16f * flick)); g.strokePath (s, PathStrokeType (th + 5.0f)); }   /* the glow */
            g.setColour (lit ? on.withMultipliedAlpha (flick) : OFF());
            g.strokePath (s, PathStrokeType (th));
        }
    }
    void seven (Graphics& g, float x, float y, float hgt, const String& s, Colour c) const
    {
        static const char* segs[] = { "abcdef", "bc", "abged", "abgcd", "fgbc", "afgcd", "afgedc", "abc", "abcdefg", "abcdfg" };
        const float w = hgt * 0.5f, t = hgt * 0.11f;
        for (auto ch : s)
        {
            const String on = ch == '-' ? "g" : (ch >= '0' && ch <= '9' ? segs[ch - '0'] : "");
            const Rectangle<float> geo[] = { { x + t, y, w - 2 * t, t }, { x + w - t, y + t, t, hgt / 2 - t * 1.5f }, { x + w - t, y + hgt / 2 + t / 2, t, hgt / 2 - t * 1.5f },
                                             { x + t, y + hgt - t, w - 2 * t, t }, { x, y + hgt / 2 + t / 2, t, hgt / 2 - t * 1.5f }, { x, y + t, t, hgt / 2 - t * 1.5f },
                                             { x + t, y + hgt / 2 - t / 2, w - 2 * t, t } };
            for (int k = 0; k < 7; ++k) { g.setColour (on.containsChar ((juce_wchar) ('a' + k)) ? c : c.withAlpha (0.07f)); g.fillRect (geo[k]); }
            x += w + hgt * 0.18f;
        }
    }
    void drawLive (Graphics& g)
    {
        using namespace fouram;
        int seed = 1000;
        for (int i = 0; i < (int) ctls.size(); ++i)
        {
            auto& c = ctls[(size_t) i];
            const Colour col = c.acc ? ACC() : ON();
            switch (c.kind)
            {
                case Big:
                {
                    const Point<float> ctr (c.hit.getCentreX(), c.hit.getY() + c.r + 6);
                    ring (g, ctr, c.r, norm (c.par), col, 28, 9.0f, ++seed);
                    seven (g, ctr.x - 22, ctr.y - 12, 24, String (roundToInt (norm (c.par) * 100)).paddedLeft ('0', 2).substring (0, 3), col);
                    text (g, c.label, { ctr.x - 60, ctr.y + 58, 120, 18 }, 14.0f, LEG());
                    break;
                }
                case Knob:
                {
                    const Point<float> ctr (c.hit.getCentreX(), c.hit.getY() + c.r + 6);
                    ring (g, ctr, c.r, norm (c.par), col, c.r > 20 ? 20 : 14, c.r > 20 ? 6.0f : 4.0f, ++seed);
                    const bool show = i == hover || i == drag;
                    text (g, show ? FourAmPlugin::text (c.par, val (c.par)) : c.label, { ctr.x - 50, ctr.y + c.r + 4, 100, 16 }, c.r > 20 ? 12.0f : 10.0f, show ? col : LEG());
                    break;
                }
                case Choice: case EngineBtn:
                {
                    const bool on = choice (c.par) == c.value;
                    if (c.kind == EngineBtn)
                    {
                        g.setColour (on ? ACC().withAlpha (0.25f) : Colours::black.withAlpha (0.4f)); g.fillPath (chamferPath (c.hit, 8));
                        worn (g, chamferPts (c.hit, 8), on ? ACC() : ON().withAlpha (0.3f), 1.4f, ++seed);
                        text (g, c.label, c.hit.withTrimmedBottom (18).translated (0, 6), 16.0f, on ? ACC() : LEG());
                        text (g, on ? "ON OSC A" : "click: onto OSC A", c.hit.withTrimmedTop (30), 9.5f, on ? LEG() : ON().withAlpha (0.4f));
                        break;
                    }
                    if (on) { g.setColour (ON()); g.fillRect (c.hit); }
                    else worn (g, { c.hit.getTopLeft(), c.hit.getTopRight(), c.hit.getBottomRight(), c.hit.getBottomLeft(), c.hit.getTopLeft() }, ON().withAlpha (0.35f), 1.0f, ++seed);
                    text (g, c.label, c.hit, c.hit.getHeight() > 26 ? 13.0f : 10.5f, on ? Colours::black : LEG());
                    break;
                }
                case Pattern:
                {
                    const int pat = p->chopPattern();
                    const float bw = c.hit.getWidth() / 16.0f;
                    Random rnd (77);
                    for (int s = 0; s < 16; ++s)
                    {
                        const bool on = ((pat >> (15 - s)) & 1) != 0;
                        g.setColour (on ? ACC().withMultipliedAlpha (0.65f + 0.35f * rnd.nextFloat()) : OFF().withAlpha (0.18f));
                        g.fillRect (c.hit.getX() + s * bw + 1, c.hit.getY(), bw * 0.78f, c.hit.getHeight());
                        if (on) { g.setColour (ON().withAlpha (0.35f)); g.fillRect (c.hit.getX() + s * bw + 2.5f, c.hit.getY(), bw * 0.78f, c.hit.getHeight()); }   /* the ghost */
                    }
                    break;
                }
                case Preset:
                {
                    g.setColour (Colours::black.withAlpha (0.7f)); g.fillRect (c.hit);
                    const String n = (p->presetName().contains (" - ") ? p->presetName().fromFirstOccurrenceOf (" - ", false, false) : p->presetName());
                    poster (g, "PLAY >  " + n.toUpperCase(), c.hit.reduced (16, 0), 30.0f, Colours::white.withAlpha (0.92f), Justification::centredLeft, 2.0f);
                    const auto now = Time::getCurrentTime();
                    text (g, "SP " + now.formatted ("%H:%M:%S"), c.hit.reduced (12, 0), 13.0f, LEG(), Justification::centredRight);
                    break;
                }
                case PrevNext: text (g, c.label, c.hit, 26.0f, ON()); break;
                case EngLabel:
                    text (g, c.label + "  " + String (fouram::choiceName (c.par, choice (c.par))) + "  >", c.hit, 13.0f, LEG());
                    break;
                case Card:
                {
                    bool on = false; String desc, amount;
                    if (c.par == fouram::OSCA) { on = choice (fouram::OSCA) == c.value; desc = c.value == 3 ? "the Memphis bell as an oscillator" : "amapiano bass, the pitch drops in"; }
                    else if (c.par == fouram::GLIDE) { on = val (fouram::GLIDE) > 0.001f && choice (fouram::VMODE) > 0; desc = "mono, slides between notes"; }
                    else { on = val (c.par) > 0.001f; desc = "hard 808 clip, loud and dirty"; }
                    if (on && c.par != fouram::OSCA) amount = String (roundToInt (norm (c.par) * 100));
                    g.setColour (on ? ACC().withAlpha (0.22f) : Colours::black.withAlpha (0.45f)); g.fillPath (chamferPath (c.hit, 9));
                    worn (g, chamferPts (c.hit, 9), on ? ACC() : ON().withAlpha (0.22f), 1.5f, ++seed);
                    poster (g, c.label, { c.hit.getX() + 14, c.hit.getY() + 3, 220, 22 }, 17.0f, on ? ACC() : LEG(), Justification::centredLeft, 1.2f);
                    text (g, desc, { c.hit.getX() + 14, c.hit.getY() + 25, 240, 14 }, 10.0f, on ? LEG() : ON().withAlpha (0.3f), Justification::centredLeft, false);
                    if (amount.isNotEmpty()) seven (g, c.hit.getRight() - 50, c.hit.getY() + 11, 22, amount.paddedLeft ('0', 2), ACC());
                    break;
                }
                case Save: worn (g, chamferPts (c.hit, 7), ACC(), 1.3f, ++seed); text (g, c.label, c.hit, 14.0f, ACC()); break;
                case SkinBtn:
                    worn (g, chamferPts (c.hit, 7), ON().withAlpha (0.6f), 1.3f, ++seed);
                    text (g, skin == 0 ? "SKIN: CYAN" : "SKIN: PURPLE", c.hit, 12.0f, LEG());
                    break;
            }
        }
        /* the displays: oscillators, filter curve, envelopes, pitch drift */
        oscWave (g, { 520, 128, 150, 70 }, choice (OSCA), ON(), 11);
        oscWave (g, { 688, 128, 150, 70 }, choice (OSCB), ACC(), 12);
        filterCurve (g, { 878, 126, 314, 92 });
        envShape (g, { 40, 392, 170, 98 }, FATT, ON(), 21);
        envShape (g, { 225, 392, 170, 98 }, AATT, ACC(), 22);
        {
            std::vector<Point<float>> pts;
            const float t = (float) (Time::getMillisecondCounter() % 100000) * 0.001f, wv = val (WOBBLE);
            for (int i = 0; i <= 330; i += 3)
                pts.push_back ({ 452.0f + (float) i, 565.0f + wv * (std::sin ((float) i * 0.05f + t * 2.0f) * 14.0f + std::sin ((float) i * 0.31f + t * 9.0f) * 3.0f) });
            worn (g, pts, ON(), 1.8f, 33);
        }
    }
    void oscWave (Graphics& g, Rectangle<float> r, int eng, Colour c, int seed) const
    {
        g.setColour (Colours::black.withAlpha (0.45f)); g.fillRect (r);
        std::vector<Point<float>> pts;
        const float sh = val (fouram::SHAPE);
        for (int i = 0; i <= (int) r.getWidth() - 12; i += 2)
        {
            const float t = (float) i / (r.getWidth() - 12) * 2.0f, ph = t - std::floor (t);
            float v = 0;
            switch (eng)
            {
                case 1: for (float d : { -0.06f, 0.0f, 0.06f }) v += std::sin (2 * MathConstants<float>::pi * t * (1 + d) + d * 30) * 0.33f; break;
                case 2: v = std::sin (2 * MathConstants<float>::pi * t) * (1 - sh) + std::sin (6 * MathConstants<float>::pi * t + sh * 4) * sh * 0.7f; break;
                case 3: v = (ph < 0.5f ? 0.6f : -0.6f) * 0.5f + (std::fmod (ph * 1.48f, 1.0f) < 0.5f ? 0.3f : -0.3f); break;
                case 4: v = std::sin (2 * MathConstants<float>::pi * t * (1.0f + 1.5f * std::exp (-t * 3))) * std::exp (-t * 0.8f); break;
                default: v = sh < 0.34f ? 1 - 4 * std::abs (ph - 0.5f) : (sh < 0.67f ? 2 * ph - 1 : (ph < 0.5f ? 0.8f : -0.8f)); break;
            }
            pts.push_back ({ r.getX() + 6 + (float) i, r.getCentreY() - v * r.getHeight() * 0.4f });
        }
        worn (g, pts, c, 1.7f, seed);
    }
    void filterCurve (Graphics& g, Rectangle<float> r) const
    {
        g.setColour (Colours::black.withAlpha (0.45f)); g.fillRect (r);
        const float cut = norm (fouram::CUTOFF), res = val (fouram::RESO);
        const int type = choice (fouram::FILTER);
        const float mode = val (fouram::FMODE);
        std::vector<Point<float>> pts;
        for (int i = 0; i <= (int) r.getWidth(); i += 3)
        {
            const float f = (float) i / r.getWidth();
            const float order = type == 3 ? 4.0f : 8.0f;
            float lp = 1.0f / (1.0f + std::pow (f / jmax (0.02f, cut), order));
            float hp = 1.0f - 1.0f / (1.0f + std::pow (f / jmax (0.02f, cut), order));
            float gn = type == 3 ? (mode < 0.5f ? lp + (1 - lp - hp) * 0 - (mode * 2) * (1 - lp - hp) * 0 : hp) : lp;
            if (type == 3) gn = lp * (1 - mode) + hp * mode;
            if (type == 0) gn = lp * (1 - mode) + hp * mode;
            const float peak = res * 0.9f * std::exp (-std::pow ((f - cut) / 0.045f, 2.0f));
            pts.push_back ({ r.getX() + (float) i, r.getBottom() - 8 - jlimit (0.0f, 1.4f, gn * 0.62f + peak) * (r.getHeight() - 16) / 1.4f });
        }
        worn (g, pts, ON(), 2.3f, 41);
    }
    void envShape (Graphics& g, Rectangle<float> r, int base, Colour c, int seed) const
    {
        g.setColour (Colours::black.withAlpha (0.45f)); g.fillRect (r);
        const float a = norm (base) * 0.3f + 0.02f, d = norm (base + 1) * 0.3f + 0.04f, s = norm (base + 2), rl = norm (base + 3) * 0.3f + 0.04f;
        const float x0 = r.getX() + 6, wd = r.getWidth() - 12, y0 = r.getBottom() - 6, ht = r.getHeight() - 12;
        const float tot = a + d + 0.2f + rl;
        std::vector<Point<float>> pts = { { x0, y0 }, { x0 + wd * a / tot, y0 - ht }, { x0 + wd * (a + d) / tot, y0 - ht * s },
                                          { x0 + wd * (a + d + 0.2f) / tot, y0 - ht * s }, { x0 + wd, y0 } };
        worn (g, pts, c, 2.2f, seed);
    }
    /* a preset change: a few rows of the picture jump sideways, for a moment (strips of the still layer) */
    void glitchOverlay (Graphics& g)
    {
        if (cache.isNull()) return;
        Random rnd (glitchT * 97 + 3);
        const auto off = offset (cacheScale);
        for (int i = 0; i < 4; ++i)
        {
            const int y = rnd.nextInt (jmax (1, cache.getHeight() - 20)), h = 3 + rnd.nextInt (10), dx = rnd.nextInt (40) - 20;
            g.drawImage (cache, (int) off.x + dx, (int) off.y + y, cache.getWidth(), h, 0, y, cache.getWidth(), h);
        }
    }
};
