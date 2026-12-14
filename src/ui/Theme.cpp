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
        Typeface::Ptr bold = Typeface::createSystemTypefaceFor (BinaryData::FiraSansBold_ttf, BinaryData::FiraSansBold_ttfSize);
        Typeface::Ptr semi = Typeface::createSystemTypefaceFor (BinaryData::FiraSansSemiBold_ttf, BinaryData::FiraSansSemiBold_ttfSize);
        Image tag = ImageCache::getFromMemory (BinaryData::swtdr34mztag_png, BinaryData::swtdr34mztag_pngSize);
        std::map<String, Image> coats;
        Rectangle<int> coatWindow;
    };
    Res* res = nullptr;
    Res& R() { if (res == nullptr) res = new Res(); return *res; }

    float hash (uint32 s) { s ^= s >> 16; s *= 0x7feb352d; s ^= s >> 15; s *= 0x846ca68b; s ^= s >> 16; return (float) (s & 0xffffff) / 16777216.0f; }
}

Font font (float h, bool bold)
{
    return Font (FontOptions (bold ? R().bold : R().semi).withHeight (h));
}

void releaseCaches()
{
    delete res; res = nullptr;
    fb_art::releaseCaches();
}

void coat (Graphics& g, Rectangle<int> a, Rectangle<int> window, uint32 seed, Colour base)
{
    if (a.isEmpty()) return;
    auto& r = R();
    if (window != r.coatWindow) { r.coats.clear(); r.coatWindow = window; }
    const String key = a.toString() + "/" + String (seed) + "/" + base.toString();
    auto it = r.coats.find (key);
    if (it == r.coats.end())
    {
        if (r.coats.size() > 40) r.coats.clear();
        std::vector<fb_art::Print> prints;
        auto img = fb_art::powderCoat (a.getWidth(), a.getHeight(), 1.0f, base, seed, (float) a.getX(), (float) a.getY(), prints);
        it = r.coats.emplace (key, img).first;
    }
    g.drawImageAt (it->second, a.getX(), a.getY());
}

void well (Graphics& g, Rectangle<float> r, float corner)
{
    g.setColour (WELL);
    g.fillRoundedRectangle (r, corner);
    /* the lip: dark above (in the shadow of the edge), a hair of light below */
    g.setGradientFill (ColourGradient (Colour (0x70000000), r.getX(), r.getY(), Colours::transparentBlack, r.getX(), r.getY() + 8, false));
    g.fillRoundedRectangle (r, corner);
    g.setColour (Colour (0x14ffffff));
    g.drawLine (r.getX() + corner, r.getBottom() - 0.5f, r.getRight() - corner, r.getBottom() - 0.5f, 1.0f);
    g.setColour (Colour (0x80000000));
    g.drawRoundedRectangle (r.reduced (0.5f), corner, 1.0f);
}

void glass (Graphics& g, Rectangle<float> r)
{
    /* smoked glass: a broad, soft lamp reflection from the top left, brighter at the top, the bezel's shadow below */
    g.setGradientFill (ColourGradient (Colour (0x16ffffff), r.getX(), r.getY(), Colours::transparentWhite, r.getX() + r.getWidth() * 0.45f, r.getBottom(), false));
    g.fillRoundedRectangle (r, 3.0f);
    g.setGradientFill (ColourGradient (Colour (0x0affffff), r.getX(), r.getY(), Colours::transparentWhite, r.getX(), r.getY() + r.getHeight() * 0.4f, false));
    g.fillRoundedRectangle (r, 3.0f);
    g.setGradientFill (ColourGradient (Colours::transparentBlack, r.getX(), r.getBottom() - 6, Colour (0x50000000), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 3.0f);
}

void glowText (Graphics& g, const String& s, Rectangle<float> r, Justification j, float h, Colour c)
{
    g.setFont (font (h));
    const float rad[] = { 3.0f, 2.0f, 1.0f };
    const float al[]  = { 0.05f, 0.08f, 0.14f };
    for (int k = 0; k < 3; ++k)
    {
        g.setColour (c.withAlpha (al[k]));
        for (int i = 0; i < 8; ++i)
        {
            float a = (float) i * MathConstants<float>::twoPi / 8;
            g.drawText (s, r.translated (std::cos (a) * rad[k], std::sin (a) * rad[k]), j, false);
        }
    }
    g.setColour (c.interpolatedWith (Colours::white, 0.45f));
    g.drawText (s, r, j, false);
}

void cap (Graphics& g, Rectangle<float> r, float on, uint32 seed, Colour light)
{
    const float wear = hash (seed * 7 + 1), shade = hash (seed * 13 + 5);
    const float corner = jmin (r.getWidth(), r.getHeight()) * 0.16f;
    /* the shadow it throws on the panel, inside its own box */
    g.setColour (Colour (0x55000000));
    g.fillRoundedRectangle (r.translated (0, 1.5f), corner);

    auto c = r.reduced (0.5f);
    if (on <= 0.0f)
    {
        Colour rub = Colour (0xff1d1f27).brighter (shade * 0.10f);
        g.setGradientFill (ColourGradient (rub.brighter (0.15f), c.getX(), c.getY(), rub.darker (0.35f), c.getX(), c.getBottom(), false));
        g.fillRoundedRectangle (c, corner);
    }
    else
    {
        /* lit from inside: the middle almost white, deeper towards the rim */
        Colour mid = light.interpolatedWith (Colours::white, 0.55f);
        ColourGradient gr (mid.withMultipliedAlpha (on), c.getCentreX(), c.getCentreY(),
                           light.darker (0.55f).withMultipliedAlpha (0.6f + 0.4f * on), c.getX(), c.getY(), true);
        gr.addColour (0.55, light.withMultipliedAlpha (0.9f * on + 0.1f));
        g.setColour (Colour (0xff1a1d21));
        g.fillRoundedRectangle (c, corner);
        g.setGradientFill (gr);
        g.fillRoundedRectangle (c, corner);
    }
    /* the rubber's fine dot grid */
    if (c.getWidth() > 14)
    {
        g.setColour (Colour (on > 0 ? 0x14000000 : 0x10ffffff));
        for (float y = c.getY() + 3; y < c.getBottom() - 2; y += 3)
            for (float x = c.getX() + 3; x < c.getRight() - 2; x += 3)
                g.fillRect (x, y, 1.0f, 1.0f);
    }
    /* thumb gloss in the middle (worn smooth), a little dirt along the bottom */
    g.setColour (Colours::white.withAlpha (0.03f + wear * 0.05f));
    g.fillEllipse (c.reduced (c.getWidth() * 0.28f, c.getHeight() * 0.3f).translated ((wear - 0.5f) * 3, -1));
    g.setColour (Colour (0x22000000));
    g.fillRoundedRectangle (c.withTop (c.getBottom() - 2.5f), 1.5f);
    /* the edge: catches the lamp at the top */
    g.setColour (Colour (on > 0 ? 0x30ffffff : 0x1effffff));
    g.drawLine (c.getX() + corner, c.getY() + 0.8f, c.getRight() - corner, c.getY() + 0.8f, 1.0f);
    g.setColour (Colour (0xa0000000));
    g.drawRoundedRectangle (c, corner, 1.0f);
}

void print (Graphics& g, const String& s, Rectangle<float> r, Justification j, float h, Colour c, int lines)
{
    g.setFont (font (h, h < 13));
    g.setColour (c);
    g.drawFittedText (s, r.toNearestInt(), j, lines, 0.9f);
}

void makerTag (Graphics& g, Rectangle<float> r)
{
    auto& img = R().tag;
    if (img.isValid())
    {
        g.setOpacity (0.85f);
        g.drawImage (img, r, RectanglePlacement::xRight | RectanglePlacement::yMid);
        g.setOpacity (1.0f);
    }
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
static Point<float> inWindow (Component& c)
{
    auto* top = c.getTopLevelComponent();
    return top->getLocalPoint (&c, c.getLocalBounds().toFloat().getCentre());
}

void ArtKnob::paint (Graphics& g)
{
    auto at = inWindow (*this);
    auto imgs = fb_art::knob (d, { std::round (at.x), std::round (at.y) }, var, theme::ART);
    const float size = imgs.size;
    Rectangle<float> r (((float) getWidth() - size) * 0.5f, ((float) getHeight() - size) * 0.5f, size, size);
    g.drawImage (imgs.body, r, RectanglePlacement::stretchToFit);

    const float v = get ? jlimit (0.0f, 1.0f, get()) : 0.5f;
    const float a = -0.75f * MathConstants<float>::pi + 1.5f * MathConstants<float>::pi * v, R = d * 0.5f;
    const float cx = r.getCentreX(), cy = r.getCentreY(), sx = std::sin (a), sy = -std::cos (a);
    g.setColour (Colour (0x60000000));
    g.drawLine (cx + sx * R * 0.16f, cy + sy * R * 0.16f + 0.5f, cx + sx * R * 0.8f, cy + sy * R * 0.8f + 0.5f, d * 0.075f + 0.8f);
    g.setColour (Colour (0xfff0eee6).withAlpha (0.94f));
    g.drawLine (cx + sx * R * 0.16f, cy + sy * R * 0.16f, cx + sx * R * 0.71f, cy + sy * R * 0.71f, d * 0.075f);
    g.drawImage (imgs.gloss, r, RectanglePlacement::stretchToFit);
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
    const float cx = (float) getWidth() * 0.5f, top = 18.0f, bot = top + travel();
    /* the slot and its scale */
    g.setColour (Colour (0xff07080a));
    g.fillRoundedRectangle (cx - 2.5f, top - 4, 5, bot - top + 8, 2.5f);
    g.setColour (Colour (0x18ffffff));
    g.drawLine (cx + 3, top - 4, cx + 3, bot + 4, 1.0f);
    for (int i = 0; i <= 10; ++i)
    {
        const float y = top + travel() * (float) i / 10.0f;
        g.setColour (theme::DIM.withAlpha (i == 2 ? 0.9f : 0.45f));
        g.drawLine (cx - 15, y, cx - 9, y, i == 2 ? 1.5f : 1.0f);
        g.drawLine (cx + 9, y, cx + 15, y, i == 2 ? 1.5f : 1.0f);
    }
    const float v = get ? jlimit (0.0f, 1.0f, get()) : 0.75f;
    const float cy = top + (1.0f - v) * travel();
    auto capR = Rectangle<float> (cx - 20.0f, cy - 15.0f, 40.0f, 30.0f);
    g.setColour (Colour (0x70000000));
    g.fillRoundedRectangle (capR.translated (0, 3), 4);
    const float shade = (float) (var % 7) * 0.012f;
    g.setGradientFill (ColourGradient (Colour (0xff3a3d45).brighter (shade), capR.getX(), capR.getY(), Colour (0xff15161b), capR.getX(), capR.getBottom(), false));
    g.fillRoundedRectangle (capR, 4);
    g.setColour (Colour (0x26ffffff));
    g.drawHorizontalLine ((int) capR.getY() + 1, capR.getX() + 4, capR.getRight() - 4);
    for (int i = -2; i <= 2; ++i)   /* the grip ribs */
    {
        g.setColour (Colour (0x55000000));
        g.drawHorizontalLine ((int) (cy + (float) i * 4.5f) + 1, capR.getX() + 5, capR.getRight() - 5);
        g.setColour (Colour (0x14ffffff));
        g.drawHorizontalLine ((int) (cy + (float) i * 4.5f), capR.getX() + 5, capR.getRight() - 5);
    }
    g.setColour (Colour (0xfff0eee6));
    g.fillRect (capR.getX() + 3, cy - 1.0f, capR.getWidth() - 6, 2.0f);
    g.setColour (Colour (0xa0000000));
    g.drawRoundedRectangle (capR, 4, 1.0f);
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
    theme::print (g, text, r.reduced (3, 0), Justification::centred, textHeight, on ? Colour (0xff0b1215) : theme::TEXT);
}
