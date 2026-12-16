/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
#include "Hologram.h"
#include "BinaryData.h"
#include "Theme.h"

static File holoFile() { return File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("D4WN").getChildFile ("hologram.txt"); }
bool Hologram::enabled() { static int on = holoFile().loadFileAsString().trim() == "0" ? 0 : 1; return on != 0; }
void Hologram::setEnabled (bool on)
{
    holoFile().getParentDirectory().createDirectory();
    holoFile().replaceWithText (on ? "1" : "0");
}

Hologram::Hologram()
{
    setInterceptsMouseClicks (false, false);
    img = ImageCache::getFromMemory (BinaryData::hologram_png, BinaryData::hologram_pngSize);
    glow = ImageCache::getFromMemory (BinaryData::hologram_glow_png, BinaryData::hologram_glow_pngSize);
    glitchAt = t0 + 4000.0;
}

void Hologram::update()
{
    const bool run = enabled() && isShowing() && getHeight() > 160 && img.isValid();
    if (run && ! isTimerRunning()) startTimerHz (24);
    if (! run && isTimerRunning()) stopTimer();
}

void Hologram::timerCallback()
{
    if (! enabled()) { stopTimer(); repaint(); return; }
    const double now = Time::getMillisecondCounterHiRes();
    if (now > glitchAt && glitchUntil < now)
    {
        glitchUntil = now + 120.0 + rnd.nextFloat() * 220.0;
        glitchY = rnd.nextFloat();
        glitchH = 0.02f + rnd.nextFloat() * 0.06f;
        glitchDx = (rnd.nextBool() ? 1.0f : -1.0f) * (3.0f + rnd.nextFloat() * 6.0f);
        glitchAt = now + 5000.0 + rnd.nextFloat() * 9000.0;
    }
    repaint();
}

void Hologram::paint (Graphics& g)
{
    if (! enabled() || ! img.isValid() || getHeight() < 160) return;
    const double now = Time::getMillisecondCounterHiRes();
    const float t = (float) ((now - t0) / 1000.0);
    /* big: the figure is wider than the inspector, her sides and (on small screens) her legs are cut off */
    const float sc = (float) getWidth() * 1.55f / ((float) img.getWidth() * 0.84f);
    const float w = img.getWidth() * sc, h = img.getHeight() * sc;
    const float breathe = 1.0f + 0.006f * std::sin (t * MathConstants<float>::twoPi / 5.5f);
    const float sway = 1.4f * std::sin (t * MathConstants<float>::twoPi / 9.0f);
    const bool glitch = now < glitchUntil;
    float alpha = 0.42f + 0.03f * std::sin (t * 1.7f);
    if (glitch) alpha *= 0.55f + 0.45f * rnd.nextFloat();
    const float x = (getWidth() - w) * 0.5f + sway, y = 18.0f - img.getHeight() * 0.02f * sc - h * (breathe - 1.0f);
    auto dest = Rectangle<float> (x, y, w, h * breathe);
    alpha *= 0.96f + 0.08f * rnd.nextFloat();   /* the projector's own tiny unrest */
    /* the bloom: a soft halo that breathes with her */
    if (glow.isValid())
    {
        g.setOpacity (alpha * (0.55f + 0.2f * std::sin (t * MathConstants<float>::twoPi / 5.5f)));
        g.drawImage (glow, dest.expanded (w * 0.06f, h * 0.02f), RectanglePlacement::stretchToFit);
    }
    /* a faint second image a hair to the side: the projection never quite lines up */
    g.setOpacity (alpha * 0.22f);
    g.drawImage (img, dest.translated (2.0f, 0.0f), RectanglePlacement::stretchToFit);
    g.setOpacity (alpha);
    g.drawImage (img, dest, RectanglePlacement::stretchToFit);
    /* a band of light sweeps up through her every few seconds */
    {
        const float period = 7.0f, ph = std::fmod (t, period) / period;
        if (ph < 0.45f)
        {
            const float by = dest.getBottom() - dest.getHeight() * (ph / 0.45f);
            Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (Rectangle<float> (dest.getX(), by - dest.getHeight() * 0.05f, dest.getWidth(), dest.getHeight() * 0.1f).toNearestInt());
            g.setOpacity (jmin (1.0f, alpha * 1.6f));
            g.drawImage (img, dest, RectanglePlacement::stretchToFit);
        }
    }
    if (glitch)
    {
        /* a band of the projection slips sideways for a moment */
        Graphics::ScopedSaveState ss (g);
        auto band = dest.withY (dest.getY() + dest.getHeight() * glitchY).withHeight (dest.getHeight() * glitchH);
        g.reduceClipRegion (band.toNearestInt());
        g.setColour (theme::dark (0xff0d0f12));
        g.fillRect (band);
        g.setOpacity (alpha * 1.3f);
        g.drawImage (img, dest.translated (glitchDx, 0), RectanglePlacement::stretchToFit);
    }
    /* she melts into the panel at the top and bottom edge */
    g.setOpacity (1.0f);
    const Colour bgc = theme::dark (0xff0d0f12);
    g.setGradientFill (ColourGradient (bgc, 0, 0, bgc.withAlpha (0.0f), 0, 34, false));
    g.fillRect (0, 0, getWidth(), 34);
    g.setGradientFill (ColourGradient (bgc.withAlpha (0.0f), 0, (float) getHeight() - 60, bgc, 0, (float) getHeight(), false));
    g.fillRect (0, getHeight() - 60, getWidth(), 60);
    /* scanlines that run down slowly, only over the figure */
    g.setOpacity (1.0f);
    const float off = std::fmod (t * 12.0f, 4.0f);
    g.setColour (theme::dark (0xff0d0f12).withAlpha (0.35f));
    for (float yy = dest.getY() + off; yy < dest.getBottom(); yy += 4.0f)
        g.fillRect (dest.getX(), yy, dest.getWidth(), 1.0f);
}
