/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
/* The look shared by every view: the SWTD plugins' materials (powder coat lit by one lamp, rubber caps that glow
 * from inside, displays behind glass), one glow colour (cyan), Fira Sans. */
#pragma once
#include "../Common.h"
#include "Art.h"

namespace theme
{
    const Colour BG       { 0xff0e0f12 };   /* dark, the SWTD studio palette (HERZRASEN) */
    const Colour COAT     { 0xff141519 };   /* the chassis' powder coat */
    const Colour WELL     { 0xff0e0f12 };   /* recessed areas: grids, lanes */
    const Colour WELL_HI  { 0xff15161c };
    const Colour LINE     { 0xff23252d };
    const Colour LINE_HI  { 0xff2c2f3a };
    const Colour TEXT     { 0xffe9eef0 };   /* off-white print */
    const Colour DIM      { 0xff7d8590 };
    const Colour GLOW     { 0xff00d4ff };   /* the one light colour */
    const Colour REC      { 0xffff3b3b };   /* only for recording */
    const Colour CLIP     { 0xff1f6f7c };
    constexpr float ART = 2.0f;             /* the materials' pixels per unit */

    Font font (float height, bool bold = true);

    /* a slab of powder coat, lit by the lamp at the top left of the window; cached per size */
    void coat (Graphics&, Rectangle<int> area, Rectangle<int> window, uint32 seed, Colour base = COAT);
    /* a recessed well (grids, displays' surrounds) */
    void well (Graphics&, Rectangle<float>, float corner = 4.0f);
    /* glass over a display: soft reflection, the bezel's shadow at the bottom */
    void glass (Graphics&, Rectangle<float>);
    /* text that glows (display segments, active labels) */
    void glowText (Graphics&, const String&, Rectangle<float>, Justification, float height, Colour = GLOW);
    /* a rubber cap: off it is dark rubber with a fine dot grid; on it lights from inside, brightest in the middle */
    void cap (Graphics&, Rectangle<float>, float on, uint32 seed, Colour light = GLOW);
    /* the printed name under/over a control */
    void print (Graphics&, const String&, Rectangle<float>, Justification = Justification::centred, float height = 12.0f, Colour = TEXT, int lines = 1);
    void makerTag (Graphics&, Rectangle<float>);
    void releaseCaches();
}

/* menus, scrollbars, text boxes, tooltips in the same dress */
class D4wnLook : public LookAndFeel_V4
{
public:
    D4wnLook();
    Font getPopupMenuFont() override { return theme::font (15.0f, false); }
    Font getTextButtonFont (TextButton&, int h) override { return theme::font (jmin (14.0f, h * 0.55f)); }
    void drawButtonBackground (Graphics&, Button&, const Colour&, bool over, bool down) override;
    void drawButtonText (Graphics&, TextButton&, bool over, bool down) override;
};

/* a knob from the plugins' materials; value 0..1, drag up/down, double-click resets */
class ArtKnob : public Component, public SettableTooltipClient
{
public:
    ArtKnob (float diameter, uint32 variant) : d (diameter), var (variant) {}
    std::function<float()> get;
    std::function<void (float)> set;
    float resetTo = 0.5f;
    void paint (Graphics&) override;
    void mouseDown (const MouseEvent&) override;
    void mouseDrag (const MouseEvent&) override;
    void mouseDoubleClick (const MouseEvent&) override { if (set) set (resetTo); repaint(); }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w) override { if (get && set) set (jlimit (0.0f, 1.0f, get() + w.deltaY * 0.1f)); repaint(); }
private:
    float d; uint32 var; float start = 0;
};

/* a long-throw fader with a cap from the plugins' materials; value 0..1 */
class ArtFader : public Component, public SettableTooltipClient
{
public:
    explicit ArtFader (uint32 variant) : var (variant) {}
    std::function<float()> get;
    std::function<void (float)> set;
    float resetTo = 0.75f;
    void paint (Graphics&) override;
    void mouseDown (const MouseEvent&) override;
    void mouseDrag (const MouseEvent&) override;
    void mouseDoubleClick (const MouseEvent&) override { if (set) set (resetTo); repaint(); }
private:
    uint32 var; float start = 0;
    float travel() const { return (float) getHeight() - 36.0f; }
};

/* a rubber button that lights from inside; toggles or clicks */
class CapButton : public Component, public SettableTooltipClient
{
public:
    CapButton (String label, uint32 seed) : text (std::move (label)), var (seed) {}
    std::function<bool()> isOn;
    std::function<void()> onClick;
    Colour light = theme::GLOW;
    String text;
    float textHeight = 12.0f;
    void paint (Graphics&) override;
    void mouseDown (const MouseEvent&) override { if (onClick) onClick(); repaint(); }
private:
    uint32 var;
};
