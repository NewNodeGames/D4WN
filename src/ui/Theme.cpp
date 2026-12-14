/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
#include "Theme.h"
#include "BinaryData.h"
#include <map>

namespace theme
{
namespace
{
    struct Res
    {
        Typeface::Ptr bold = Typeface::createSystemTypefaceFor (BinaryData::ChakraPetchSemiBold_ttf, BinaryData::ChakraPetchSemiBold_ttfSize);
        Typeface::Ptr semi = Typeface::createSystemTypefaceFor (BinaryData::ChakraPetchMedium_ttf, BinaryData::ChakraPetchMedium_ttfSize);
        Typeface::Ptr heavy = Typeface::createSystemTypefaceFor (BinaryData::ChakraPetchBold_ttf, BinaryData::ChakraPetchBold_ttfSize);
        Image tag = ImageCache::getFromMemory (BinaryData::swtdr34mztag_png, BinaryData::swtdr34mztag_pngSize);
        Image grain;
        Res()
        {
            /* fine machined grain: faint vertical brushing and specks */
            grain = Image (Image::ARGB, 256, 256, true);
            Random r (77);
            Image::BitmapData bd (grain, Image::BitmapData::writeOnly);
            float col[256];
            for (auto& c : col) c = r.nextFloat();
            for (int y = 0; y < 256; ++y)
                for (int x = 0; x < 256; ++x)
                {
                    const float v = col[x] * 0.6f + r.nextFloat() * 0.4f;
                    const uint8 a = (uint8) (v * 9.0f);
                    bd.setPixelColour (x, y, (v > 0.5f ? Colours::white : Colours::black).withAlpha (a));
                }
        }
    };
    Res* res = nullptr;
    Res& R() { if (res == nullptr) res = new Res(); return *res; }
}

Colour trackColour (int i)
{
    static const uint32 pal[] = { 0xff00d4ff, 0xffff3b6b, 0xffffb020, 0xff3ddc84, 0xff8b5cff, 0xffff6a2b, 0xff2f8cff, 0xffff4fd8,
                                  0xffc6f432, 0xff19e3c4 };
    return Colour (pal[(size_t) ((i % 10) + 10) % 10]);
}

Font font (float h, bool bold) { return Font (FontOptions (bold ? R().bold : R().semi).withHeight (h)); }
Font mono (float h) { return Font (FontOptions (R().heavy).withHeight (h)); }

void releaseCaches() { delete res; res = nullptr; }

Path chamfer (Rectangle<float> r, float c)
{
    c = jmin (c, r.getWidth() * 0.4f, r.getHeight() * 0.4f);
    Path p;
    p.startNewSubPath (r.getX(), r.getY());
    p.lineTo (r.getRight() - c, r.getY());
    p.lineTo (r.getRight(), r.getY() + c);
    p.lineTo (r.getRight(), r.getBottom());
    p.lineTo (r.getX() + c, r.getBottom());
    p.lineTo (r.getX(), r.getBottom() - c);
    p.closeSubPath();
    return p;
}

void coat (Graphics& g, Rectangle<int> a, Rectangle<int>, uint32 seed, Colour base)
{
    if (a.isEmpty()) return;
    g.setGradientFill (ColourGradient (base.brighter (0.06f), 0, (float) a.getY(), base.darker (0.15f), 0, (float) a.getBottom(), false));
    g.fillRect (a);
    Graphics::ScopedSaveState ss (g);
    g.reduceClipRegion (a);
    g.setTiledImageFill (R().grain, (int) (seed * 37) % 256, (int) (seed * 91) % 256, 1.0f);
    g.fillRect (a);
    g.setColour (Colour (0x12ffffff));
    g.drawHorizontalLine (a.getY(), (float) a.getX(), (float) a.getRight());
}

void well (Graphics& g, Rectangle<float> r, float corner)
{
    g.setColour (WELL);
    g.fillRoundedRectangle (r, corner);
    g.setGradientFill (ColourGradient (Colour (0x60000000), r.getX(), r.getY(), Colours::transparentBlack, r.getX(), r.getY() + 6, false));
    g.fillRoundedRectangle (r, corner);
    g.setColour (LINE);
    g.drawRoundedRectangle (r.reduced (0.5f), corner, 1.0f);
}

void glass (Graphics& g, Rectangle<float> r)
{
    g.setGradientFill (ColourGradient (Colour (0x10ffffff), r.getX(), r.getY(), Colours::transparentWhite, r.getX() + r.getWidth() * 0.4f, r.getBottom(), false));
    g.fillRect (r);
    g.setColour (Colour (0x0cffffff));
    g.drawHorizontalLine ((int) r.getY(), r.getX(), r.getRight());
}

void glowText (Graphics& g, const String& s, Rectangle<float> r, Justification j, float h, Colour c)
{
    g.setFont (mono (h));
    const float rad[] = { 3.0f, 1.5f };
    const float al[]  = { 0.05f, 0.12f };
    for (int k = 0; k < 2; ++k)
    {
        g.setColour (c.withAlpha (al[k]));
        for (int i = 0; i < 8; ++i)
        {
            float a = (float) i * MathConstants<float>::twoPi / 8;
            g.drawText (s, r.translated (std::cos (a) * rad[k], std::sin (a) * rad[k]), j, false);
        }
    }
    g.setColour (c.interpolatedWith (Colours::white, 0.4f));
    g.drawText (s, r, j, false);
}

void cap (Graphics& g, Rectangle<float> r, float on, uint32, Colour light)
{
    const float cut = jmin (7.0f, r.getHeight() * 0.3f);
    auto p = chamfer (r.reduced (0.5f), cut);
    if (on <= 0.0f)
    {
        g.setGradientFill (ColourGradient (Colour (0xff1a1d22), r.getX(), r.getY(), Colour (0xff0d0f12), r.getX(), r.getBottom(), false));
        g.fillPath (p);
        g.setColour (LINE_HI);
        g.strokePath (p, PathStrokeType (1.0f));
        g.setColour (Colour (0x14ffffff));
        g.drawHorizontalLine ((int) r.getY() + 1, r.getX() + 2, r.getRight() - cut - 1);
    }
    else
    {
        g.setGradientFill (ColourGradient (light.interpolatedWith (Colours::white, 0.25f).withMultipliedAlpha (on), r.getCentreX(), r.getY(),
                                           light.darker (0.5f).withMultipliedAlpha (0.5f + 0.5f * on), r.getCentreX(), r.getBottom(), false));
        g.fillPath (p);
        g.setColour (light.interpolatedWith (Colours::white, 0.5f).withAlpha (0.9f));
        g.strokePath (p, PathStrokeType (1.0f));
    }
}

void print (Graphics& g, const String& s, Rectangle<float> r, Justification j, float h, Colour c, int lines)
{
    g.setFont (font (h * 1.08f, true));
    g.setColour (c);
    g.drawFittedText (s, r.toNearestInt(), j, lines, 0.9f);
}

void makerTag (Graphics& g, Rectangle<float> r)
{
    auto& img = R().tag;
    if (! img.isValid()) return;
    g.setOpacity (0.6f);
    g.drawImage (img, r, RectanglePlacement::xRight | RectanglePlacement::yMid);
    g.setOpacity (1.0f);
}
void dawnLine (Graphics& g, Rectangle<float> r)
{
    ColourGradient gr (Colour (0xff5b2bff), r.getX(), 0, GLOW, r.getRight(), 0, false);
    gr.addColour (0.25, Colour (0xffff3b6b));
    gr.addColour (0.5, Colour (0xffffb020));
    g.setGradientFill (gr);
    g.fillRect (r);
    g.setGradientFill (ColourGradient (Colour (0x30ffb020), r.getCentreX(), r.getY(), Colours::transparentBlack, r.getCentreX(), r.getBottom() + 14, false));
    g.fillRect (r.withHeight (r.getHeight() + 14).withSizeKeepingCentre (r.getWidth() * 0.6f, r.getHeight() + 14));
}

/* the mark: a half disc resting on the horizon - a D turned on its back, and the sun the moment it rises.
   One colour, no rays, no gradient. */
void sun (Graphics& g, Rectangle<float> r)
{
    const float w = jmin (r.getWidth(), r.getHeight() * 1.6f), rad = w * 0.4f;
    const float cx = r.getCentreX(), base = r.getCentreY() + rad * 0.45f;
    Path p;
    p.addCentredArc (cx, base, rad, rad, 0, -MathConstants<float>::halfPi, MathConstants<float>::halfPi, true);
    p.closeSubPath();
    g.setColour (TEXT);
    g.fillPath (p);
    g.fillRect (cx - w * 0.5f, base + rad * 0.2f, w, jmax (2.5f, rad * 0.16f));
}
} // namespace theme

/* ------------------------------------------------------------------------------------ look --- */
D4wnLook::D4wnLook()
{
    using namespace theme;
    setColour (PopupMenu::backgroundColourId, Colour (0xff1b1e22));
    setColour (PopupMenu::textColourId, TEXT);
    setColour (PopupMenu::headerTextColourId, GLOW);
    setColour (PopupMenu::highlightedBackgroundColourId, GLOW.withAlpha (0.25f));
    setColour (PopupMenu::highlightedTextColourId, Colours::white);
    setColour (ResizableWindow::backgroundColourId, BG);
    setColour (DocumentWindow::backgroundColourId, BG);
    setColour (TextButton::buttonColourId, Colour (0xff2b2f34));
    setColour (TextButton::textColourOffId, TEXT);
    setColour (TextEditor::backgroundColourId, WELL);
    setColour (TextEditor::textColourId, TEXT);
    setColour (TextEditor::outlineColourId, LINE);
    setColour (ScrollBar::thumbColourId, LINE_HI);
    setColour (TooltipWindow::backgroundColourId, Colour (0xff1b1e22));
    setColour (TooltipWindow::textColourId, TEXT);
    setColour (ListBox::backgroundColourId, WELL);
    setColour (ListBox::textColourId, TEXT);
    setColour (TableHeaderComponent::backgroundColourId, COAT);
    setColour (TableHeaderComponent::textColourId, TEXT);
    setColour (ComboBox::backgroundColourId, WELL);
    setColour (ComboBox::textColourId, TEXT);
    setColour (Label::textColourId, TEXT);
    setColour (AlertWindow::backgroundColourId, COAT);
    setColour (AlertWindow::textColourId, TEXT);
    setDefaultSansSerifTypeface (font (14.0f, false).getTypefacePtr());
}

void D4wnLook::drawPopupMenuBackground (Graphics& g, int w, int h)
{
    g.fillAll (Colour (0xff101215));
    g.setColour (theme::LINE_HI);
    g.drawRect (0, 0, w, h);
    g.setColour (theme::GLOW);
    g.fillRect (0, 0, w, 2);
}

void D4wnLook::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    theme::cap (g, b.getLocalBounds().toFloat().reduced (1.5f), b.getToggleState() ? 0.8f : 0.0f, (uint32) b.getName().hashCode());
    if (over || down) { g.setColour (Colours::white.withAlpha (down ? 0.08f : 0.04f)); g.fillRoundedRectangle (b.getLocalBounds().toFloat().reduced (2), 3); }
}

void D4wnLook::drawButtonText (Graphics& g, TextButton& b, bool, bool)
{
    theme::print (g, b.getButtonText(), b.getLocalBounds().toFloat().reduced (4, 0), Justification::centred,
                  jmin (14.0f, (float) b.getHeight() * 0.48f), b.getToggleState() ? Colour (0xff0b1215) : theme::TEXT);
}

/* ---------------------------------------------------------------------------------- knob --- */
void ArtKnob::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    const float size = jmin (d, b.getWidth(), b.getHeight());
    auto r = b.withSizeKeepingCentre (size, size).reduced (2);
    const float v = get ? jlimit (0.0f, 1.0f, get()) : 0.5f;
    const float a0 = -0.75f * MathConstants<float>::pi, a1 = 0.75f * MathConstants<float>::pi;
    const float av = a0 + (a1 - a0) * v, from = bipolar ? 0.0f : a0;
    const float thick = jmax (2.5f, size * 0.09f);
    auto ring = r.reduced (thick * 0.5f);
    Path track; track.addCentredArc (ring.getCentreX(), ring.getCentreY(), ring.getWidth() * 0.5f, ring.getHeight() * 0.5f, 0, a0, a1, true);
    g.setColour (theme::LINE_HI);
    g.strokePath (track, PathStrokeType (thick, PathStrokeType::curved, PathStrokeType::butt));
    Path val; val.addCentredArc (ring.getCentreX(), ring.getCentreY(), ring.getWidth() * 0.5f, ring.getHeight() * 0.5f, 0, jmin (from, av), jmax (from, av), true);
    g.setColour (light.withAlpha (0.18f));
    g.strokePath (val, PathStrokeType (thick * 2.2f, PathStrokeType::curved, PathStrokeType::butt));
    g.setColour (light);
    g.strokePath (val, PathStrokeType (thick, PathStrokeType::curved, PathStrokeType::butt));
    /* the body: a dark machined disc with a bright index */
    auto body = r.reduced (thick * 1.8f);
    g.setGradientFill (ColourGradient (Colour (0xff23272d), body.getX(), body.getY(), Colour (0xff0b0c0f), body.getX(), body.getBottom(), false));
    g.fillEllipse (body);
    g.setColour (Colour (0x22ffffff));
    g.drawEllipse (body, 1.0f);
    const float cx = body.getCentreX(), cy = body.getCentreY(), R = body.getWidth() * 0.5f;
    g.setColour (theme::TEXT);
    g.drawLine (cx + std::sin (av) * R * 0.35f, cy - std::cos (av) * R * 0.35f, cx + std::sin (av) * R * 0.9f, cy - std::cos (av) * R * 0.9f, 2.0f);
    if (text) { g.setColour (theme::DIM); g.setFont (theme::mono (10.0f)); g.drawText (text(), b.removeFromBottom (11), Justification::centred); }
}

void ArtKnob::mouseDown (const MouseEvent&) { start = get ? get() : 0.0f; }
void ArtKnob::mouseDrag (const MouseEvent& e)
{
    if (! set) return;
    const float sens = e.mods.isShiftDown() ? 600.0f : 150.0f;
    set (jlimit (0.0f, 1.0f, start - (float) e.getDistanceFromDragStartY() / sens));
    repaint();
}

/* --------------------------------------------------------------------------------- fader --- */
void ArtFader::paint (Graphics& g)
{
    using namespace theme;
    const float cx = (float) getWidth() * 0.5f + 6.0f, t0 = top(), t1 = t0 + travel();
    /* the scale, left of the rail */
    if (scaleToPos)
    {
        g.setFont (mono (9.5f));
        for (float db : { 6.0f, 0.0f, -6.0f, -12.0f, -24.0f, -48.0f })
        {
            const float y = t1 - scaleToPos (db) * travel();
            g.setColour (db == 0 ? TEXT.withAlpha (0.8f) : DIM.withAlpha (0.7f));
            g.drawHorizontalLine ((int) y, cx - 10, cx - 6);
            g.drawText (db > 0 ? "+" + String ((int) db) : String ((int) db), Rectangle<float> (0, y - 6, cx - 12, 12), Justification::centredRight);
        }
    }
    const float v = get ? jlimit (0.0f, 1.0f, get()) : 0.75f;
    const float cy = t1 - v * travel();
    /* the rail and its lit part */
    g.setColour (Colour (0xff050607));
    g.fillRect (cx - 2.0f, t0 - 4, 4.0f, t1 - t0 + 8);
    g.setColour (light.withAlpha (0.15f));
    g.fillRect (cx - 4.0f, cy, 8.0f, t1 - cy + 4);
    g.setGradientFill (ColourGradient (light.interpolatedWith (Colours::white, 0.3f), cx, cy, light.darker (0.6f), cx, t1, false));
    g.fillRect (cx - 1.5f, cy, 3.0f, t1 - cy + 4);
    /* the cap: a cut blade with a lit index line */
    auto capR = Rectangle<float> (cx - 15.0f, cy - 9.0f, 30.0f, 18.0f);
    g.setColour (Colour (0x90000000));
    g.fillPath (chamfer (capR.translated (0, 2), 5));
    auto p = chamfer (capR, 5);
    g.setGradientFill (ColourGradient (Colour (0xff2c3138), capR.getX(), capR.getY(), Colour (0xff111317), capR.getX(), capR.getBottom(), false));
    g.fillPath (p);
    g.setColour (Colour (0x40ffffff));
    g.strokePath (p, PathStrokeType (1.0f));
    g.setColour (light.withAlpha (0.25f));
    g.fillRect (capR.getX() + 2, cy - 2.5f, capR.getWidth() - 4, 5.0f);
    g.setColour (light.interpolatedWith (Colours::white, 0.5f));
    g.fillRect (capR.getX() + 3, cy - 1.0f, capR.getWidth() - 6, 2.0f);
}

void ArtFader::mouseDown (const MouseEvent&) { start = get ? get() : 0.0f; }
void ArtFader::mouseDrag (const MouseEvent& e)
{
    if (! set) return;
    const float sens = e.mods.isShiftDown() ? travel() * 4 : travel();
    set (jlimit (0.0f, 1.0f, start - (float) e.getDistanceFromDragStartY() / sens));
    repaint();
}

/* -------------------------------------------------------------------------------- button --- */
void CapButton::paint (Graphics& g)
{
    const bool on = isOn && isOn();
    auto r = getLocalBounds().toFloat().reduced (2.0f);
    theme::cap (g, r, on ? 0.85f : 0.0f, var, light);
    const Colour ink = on ? Colour (0xff050607) : (icon == rec ? theme::REC : theme::TEXT);
    if (icon == none) { theme::print (g, text, r.reduced (3, 0), Justification::centred, textHeight, on ? Colour (0xff050607) : theme::TEXT); return; }
    const float s = jmin (r.getHeight() * 0.38f, 14.0f);
    auto c = r.getCentre();
    Path p;
    g.setColour (ink);
    switch (icon)
    {
        case play: p.addTriangle (c.x - s * 0.55f, c.y - s * 0.65f, c.x - s * 0.55f, c.y + s * 0.65f, c.x + s * 0.7f, c.y); g.fillPath (p); break;
        case rewind:
        {
            p.addTriangle (c.x - s * 0.95f, c.y, c.x, c.y - s * 0.6f, c.x, c.y + s * 0.6f);
            p.addTriangle (c.x - s * 0.05f, c.y, c.x + s * 0.9f, c.y - s * 0.6f, c.x + s * 0.9f, c.y + s * 0.6f);
            g.fillPath (p);
            break;
        }
        case stop: g.fillRect (Rectangle<float> (s * 1.15f, s * 1.15f).withCentre (c)); break;
        case rec:  g.fillEllipse (Rectangle<float> (s * 1.3f, s * 1.3f).withCentre (c)); break;
        case loop:
        {
            Path a; a.addCentredArc (c.x, c.y, s * 0.75f, s * 0.6f, 0, 0.5f, MathConstants<float>::twoPi - 0.3f, true);
            g.strokePath (a, PathStrokeType (2.0f));
            Path h; h.addTriangle (c.x + s * 0.45f, c.y - s * 0.95f, c.x + s * 0.95f, c.y - s * 0.55f, c.x + s * 0.3f, c.y - s * 0.3f);
            g.fillPath (h);
            break;
        }
        case bug:
        {
            auto b = Rectangle<float> (s * 0.9f, s * 1.2f).withCentre (c.translated (0, 1));
            g.fillEllipse (b);
            g.fillEllipse (Rectangle<float> (s * 0.6f, s * 0.5f).withCentre ({ c.x, b.getY() - 1 }));
            for (int i = -1; i <= 1; ++i)
            {
                const float y = c.y + (float) i * s * 0.35f + 1;
                g.drawLine (b.getX() - s * 0.35f, y - 2, b.getX(), y, 1.4f);
                g.drawLine (b.getRight(), y, b.getRight() + s * 0.35f, y - 2, 1.4f);
            }
            break;
        }
        default: break;
    }
    if (text.isNotEmpty())
        theme::print (g, text, r.withTrimmedLeft (r.getWidth() * 0.55f), Justification::centredLeft, textHeight, ink);
}
