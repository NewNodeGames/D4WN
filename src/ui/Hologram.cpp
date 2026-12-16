/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
#include "Hologram.h"
#include "BinaryData.h"
#include "Theme.h"
#include "NovaLines.h"
#include "ClickLines.h"
#include "SynthTips.h"
#include "../Session.h"
#include "../Monitor.h"

static File holoFile() { return File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("D4WN").getChildFile ("hologram.txt"); }
bool Hologram::touring = false;
bool Hologram::enabled() { static int on = holoFile().loadFileAsString().trim() == "0" ? 0 : 1; return on != 0; }
void Hologram::setEnabled (bool on)
{
    holoFile().getParentDirectory().createDirectory();
    holoFile().replaceWithText (on ? "1" : "0");
}

static File whoFile() { return File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("D4WN").getChildFile ("hologram_who.txt"); }
bool Hologram::male() { return whoFile().loadFileAsString().trim() == "m"; }
bool Hologram::chosen() { return whoFile().existsAsFile(); }
void Hologram::setMale (bool m)
{
    whoFile().getParentDirectory().createDirectory();
    whoFile().replaceWithText (m ? "m" : "f");
    for (auto* h : all()) { h->loadFigure(); h->repaint(); }
}
Array<Hologram*>& Hologram::all() { static Array<Hologram*> a; return a; }
Hologram::~Hologram() { all().removeFirstMatchingValue (this); }

void Hologram::loadFigure()
{
    /* her (the default) or him: the same D4WN, the same shimmer */
    const bool m = male();
    img = m ? ImageCache::getFromMemory (BinaryData::hologram_m_png, BinaryData::hologram_m_pngSize)
            : ImageCache::getFromMemory (BinaryData::hologram_png, BinaryData::hologram_pngSize);
    glow = m ? ImageCache::getFromMemory (BinaryData::hologram_m_glow_png, BinaryData::hologram_m_glow_pngSize)
             : ImageCache::getFromMemory (BinaryData::hologram_glow_png, BinaryData::hologram_glow_pngSize);
    headEnd = m ? 0.15f : 0.175f;   /* head and hair: top of the picture down to the neck */
}

double Hologram::clockOverride = -1.0;
static double clockMs() { return Hologram::clockOverride >= 0.0 ? Hologram::clockOverride * 1000.0 : Time::getMillisecondCounterHiRes(); }

/* her whole figure, with the slow life in it: the head bows a hair and rises again, the hair moves in a wind */
static void drawFigure (Graphics& g, const Image& img, Rectangle<float> dest, float t, float headEnd)
{
    const float iw = (float) img.getWidth(), ih = (float) img.getHeight();
    const float sx = dest.getWidth() / iw, sy = dest.getHeight() / ih;
    const float faceL = 0.40f, faceR = 0.60f;       /* the face itself stays still in the wind */
    const float nod = 1.8f * (0.5f - 0.5f * std::cos (t * MathConstants<float>::twoPi / 9.0f));
    /* body: everything below the neck, as it is */
    g.drawImage (img, (int) dest.getX(), (int) (dest.getY() + headEnd * ih * sy), (int) dest.getWidth(), (int) std::ceil (dest.getHeight() * (1.0f - headEnd)) + 1,
                 0, (int) (headEnd * ih), (int) iw, (int) (ih * (1.0f - headEnd)));
    /* head: thin rows; the higher a row, the more it dips with the nod; the hair at the sides swings */
    const int rows = jmax (1, (int) (headEnd * ih / 3.0f));
    for (int i = 0; i < rows; ++i)
    {
        const float v0 = (float) i / rows, v1 = (float) (i + 1) / rows;          /* 0 = crown, 1 = neck */
        const int srcY = (int) (v0 * headEnd * ih), srcH = jmax (1, (int) (v1 * headEnd * ih) - srcY);
        const float dy = nod * (1.0f - v0);
        const float dstY = dest.getY() + srcY * sy + dy;
        const float wind = 2.6f * std::pow (v0, 1.3f) * (std::sin (t * 2.3f + v0 * 5.0f) + 0.4f * std::sin (t * 5.1f + v0 * 11.0f));
        const int dstH = (int) std::ceil (srcH * sy) + 1;
        auto part = [&] (float a, float b, float dx)
        {
            g.drawImage (img, (int) (dest.getX() + a * iw * sx + dx), (int) dstY, (int) std::ceil ((b - a) * iw * sx) + 1, dstH,
                         (int) (a * iw), srcY, (int) ((b - a) * iw), srcH);
        };
        part (0.0f, faceL, wind);
        part (faceL, faceR, 0.0f);
        part (faceR, 1.0f, wind * 0.9f);
    }
}

static File novaFile() { return File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("D4WN").getChildFile ("nova.txt"); }
bool Hologram::talks() { static int on = novaFile().loadFileAsString().trim() == "0" ? 0 : 1; return on != 0; }
void Hologram::setTalks (bool on) { novaFile().getParentDirectory().createDirectory(); novaFile().replaceWithText (on ? "1" : "0"); }

Hologram::Hologram (Session& session) : s (session)
{
    setInterceptsMouseClicks (false, true);   /* only the answer buttons take a click */
    for (int i = 0; i < 3; ++i)
    {
        addChildComponent (answer[i]);
        answer[i].textHeight = 10.5f;
        answer[i].onClick = [this, i]
        {
            if (questionIdx == -2)
            {
                if (i == 0)
                    for (auto* t : s.tracks())
                        if (t->itemID.toString() == offerTrack)
                        {
                            const auto d = offerDesc;
                            MessageManager::callAsync ([this, t, d] { s.setInstrument (*t, &d); });
                            say ("Loaded. Play a few notes - tell me it's not better.");
                            return;
                        }
                say (i == 0 ? "That track is gone - next time." : "Fair. It's there when you want it.");
                return;
            }
            if (questionIdx < 0) return;
            const auto& q = nova::questions[questionIdx];
            s.setUiSetting (String ("nova.") + q.key, i + 1);
            say (q.replies[i]);
        };
    }
    nextThink = t0 + 1000.0;
    nextGap = 150000.0 + rnd.nextFloat() * 150000.0;
    idleSince = t0;
    all().add (this);
    setMouseCursor (MouseCursor::PointingHandCursor);
    loadFigure();
    glitchAt = t0 + 4000.0;
}

void Hologram::resized()
{
    update();
    auto b = bubbleArea().toNearestInt();
    auto row = Rectangle<int> (b.getX() + 10, b.getBottom() - 34, b.getWidth() - 20, 24);
    const int n = questionIdx == -2 ? 2 : 3, w = (row.getWidth() - 4 * (n - 1)) / n;
    for (int i = 0; i < n; ++i) { answer[i].setBounds (row.removeFromLeft (w)); row.removeFromLeft (4); }
}

Rectangle<float> Hologram::bubbleArea() const
{
    /* low on the figure, above NEXT STEP; taller when it asks */
    const float h = guide ? 138.0f : questionIdx != -1 ? 118.0f : 86.0f;
    return Rectangle<float> (12.0f, (float) getHeight() - h - 14.0f, (float) getWidth() - 24.0f, h);
}

String Hologram::pick (const char* const* lines, int n, const String& bag)
{
    /* a shuffled bag per kind of line: nothing repeats until the bag is empty */
    auto& b = bags[bag];
    if (b.isEmpty()) { for (int i = 0; i < n; ++i) b.add (i); for (int i = n - 1; i > 0; --i) b.swap (i, rnd.nextInt (i + 1)); }
    return lines[b.removeAndReturn (b.size() - 1)];
}

void Hologram::say (const String& text, int question)
{
    line = text;
    questionIdx = question;
    lineAt = lastSpoke = clockMs();
    ++spoken;
    for (int i = 0; i < 3; ++i)
    {
        answer[i].setVisible (false);
        if (question >= 0) answer[i].text = nova::questions[question].answers[i];
        if (question == -2) answer[i].text = i == 0 ? "LOAD IT" : i == 1 ? "NOT NOW" : "";
    }
    resized();
    repaint();
}

bool Hologram::synthTip (const String& trackId, const String& role)
{
    /* the genre she was told: 1 techno, 2 hip-hop, 3 something weird */
    const int g = s.uiSetting ("nova.genre", 0);
    const String genre = g == 1 ? "techno" : g == 2 ? "hiphop" : g == 3 ? "weird" : "";
    Array<PluginDescription> installed = s.swtdInstruments();
    struct Cand { const synthtips::Tip* tip; const PluginDescription* desc; };
    std::vector<Cand> have, missing;
    for (auto& tip : synthtips::tips)
    {
        const String roles (tip.roles);
        if (role.isNotEmpty() ? ! StringArray::fromTokens (roles, " ", "").contains (role) : roles.contains ("drums")) continue;
        if (role.isEmpty() && genre.isNotEmpty() && ! String (tip.genres).contains (genre)) continue;
        const PluginDescription* d = nullptr;
        for (auto& p : installed) if (synthtips::squash (p.name).contains (tip.key)) { d = &p; break; }
        (d != nullptr ? have : missing).push_back ({ &tip, d });
    }
    if (have.empty() && missing.empty()) return false;
    lastSynthTip = clockMs();
    if (! have.empty() && trackId.isNotEmpty())
    {
        const auto& c = have[(size_t) rnd.nextInt ((int) have.size())];
        offerDesc = *c.desc;
        offerTrack = trackId;
        say (String::fromUTF8 (c.tip->line) + " Want it on this track?", -2);
        return true;
    }
    const auto& pool = ! have.empty() ? have : missing;
    const auto& c = pool[(size_t) rnd.nextInt ((int) pool.size())];
    say (String::fromUTF8 (c.tip->line) + (c.desc == nullptr ? " Free in P0RT4L." : ""));
    return true;
}

#define NOVA_PICK(arr) pick (nova::arr, (int) std::size (nova::arr), #arr)

void Hologram::think()
{
    if (guide || touring || ! talks()) return;
    const double now = clockMs();
    auto& tr = s.edit->getTransport();
    const bool playing = tr.isPlaying(), recording = tr.isRecording();
    const int tracks = s.tracks().size();
    if (Desktop::getInstance().getMainMouseSource().getLastMouseDownTime().toMilliseconds() > Time::currentTimeMillis() - 1500) idleSince = now;
    const bool busy = recording || (line.isNotEmpty() && now - lineAt < 12000.0);
    if (playing) { if (playingSince == 0) { playingSince = now; praisedThisPlay = false; longLoopSaid = false; } }
    else playingSince = 0;

    /* things that just happened get an answer fast */
    if (wasRecording && ! recording) { wasRecording = false; say (NOVA_PICK (tookTake)); return; }
    wasRecording = recording;
    /* a new track with the plain 4OSC, or a track named "bass", "pad" ...: which SWTD synth fits */
    {
        const bool firstLook = knownTracks.empty() && lastTracks < 0;
        for (auto* t : s.tracks())
        {
            const auto id = t->itemID.toString();
            const bool fresh = knownTracks.insert (id).second && ! firstLook;
            if (busy || recording || now - lastSynthTip < 45000.0) continue;
            if (s.isRack (*t)) continue;   /* the D4WN rack is a drum machine already */
            const auto role = synthtips::roleOf (t->getName());
            const bool plain = t->pluginList.getPluginsOfType<te::FourOscPlugin>().size() > 0;
            if (plain && (fresh || (role.isNotEmpty() && tipped.count (id + role) == 0)))
            {
                tipped.insert (id + role);
                if (synthTip (id, role)) { lastTracks = tracks; return; }
            }
        }
    }
    if (lastTracks >= 0 && tracks > lastTracks && ! busy && now - lastSpoke > 30000.0) { lastTracks = tracks; say (NOVA_PICK (newTrack)); return; }
    lastTracks = tracks;
    if (busy) return;

    if (! greeted && now - t0 > 15000.0)
    {
        greeted = true;
        const int h = Time::getCurrentTime().getHours();
        if (h >= 5 && h < 11) say (NOVA_PICK (morning));
        else if (h >= 11 && h < 18) say (NOVA_PICK (day));
        else if (h >= 18 && h < 23) say (NOVA_PICK (evening));
        else say (NOVA_PICK (night));
        return;
    }
    if (now - lastSpoke < nextGap) return;

    if (playing && now - playingSince > 300000.0 && ! longLoopSaid) { longLoopSaid = true; nextGap = 150000.0 + rnd.nextFloat() * 150000.0; say (NOVA_PICK (longLoop)); return; }
    if (playing && now - playingSince > 40000.0 && ! praisedThisPlay)
    {
        praisedThisPlay = true;
        nextGap = 150000.0 + rnd.nextFloat() * 150000.0;
        /* every third time a question, else a compliment or a tip from what she hears */
        if (spoken % 3 == 2)
            for (int k = 0; k < (int) std::size (nova::questions); ++k)
            {
                const int q = (k + spoken) % (int) std::size (nova::questions);
                if (s.uiSetting (String ("nova.") + nova::questions[q].key, 0) == 0) { say (nova::questions[q].text, q); return; }
            }
        if (rnd.nextBool())
        {
            if (auto* m = s.monitor())
            {
                /* a quick look at the mix: low-mid build-up, harsh top, no weight, clipping */
                constexpr int n = 4096;
                HeapBlock<float> l (n), r (n);
                m->lastSamples (l, r, n);
                auto band = [&] (float hz)
                {
                    const double w = 2.0 * MathConstants<double>::pi * hz / s.engine.getDeviceManager().getSampleRate();
                    double s1 = 0, s2 = 0; const double c = 2.0 * std::cos (w);
                    for (int i = 0; i < n; ++i) { const double v = 0.5 * (l[i] + r[i]) + c * s1 - s2; s2 = s1; s1 = v; }
                    return std::sqrt (s1 * s1 + s2 * s2 - c * s1 * s2) / n;
                };
                float peak = 0; for (int i = 0; i < n; ++i) peak = jmax (peak, std::abs (l[i]), std::abs (r[i]));
                const double sub = band (60) + band (90), low = band (120), mud = band (250) + band (320), mid = band (1000), top = band (3500) + band (4500);
                const double all = sub + low + mud + mid + top + 1.0e-9;
                if (peak > 0.02f)
                {
                    if (peak > 0.99f) { say (NOVA_PICK (tipLoud)); return; }
                    if (mud / all > 0.42) { say (NOVA_PICK (tipMud)); return; }
                    if (top / all > 0.35) { say (NOVA_PICK (tipHarsh)); return; }
                    if ((sub + low) / all < 0.12) { say (NOVA_PICK (tipThin)); return; }
                }
            }
            say (NOVA_PICK (tipGeneral));
            return;
        }
        if (rnd.nextInt (4) == 0 && synthTip ({}, {})) return;
        bool drums = false, bass = false;
        for (auto* t : s.tracks()) { drums = drums || s.isRack (*t); bass = bass || t->getName().containsIgnoreCase ("bass"); }
        const int r = rnd.nextInt (3);
        if (r == 0 && drums) say (NOVA_PICK (praiseDrums));
        else if (r == 1 && bass) say (NOVA_PICK (praiseBass));
        else say (NOVA_PICK (praiseGeneral));
        return;
    }
    if (! playing && now - idleSince > 240000.0) { idleSince = now; nextGap = 200000.0 + rnd.nextFloat() * 200000.0; say (NOVA_PICK (idle)); }
}

void Hologram::update()
{
    const bool run = (guide || enabled()) && isShowing() && getHeight() > 160 && img.isValid();
    if (run && ! isTimerRunning()) startTimerHz (24);
    if (! run && isTimerRunning()) stopTimer();
}

void Hologram::timerCallback()
{
    if (clockMs() > nextThink) { nextThink = clockMs() + 1000.0; think(); }
    if (! guide && ! enabled()) { stopTimer(); repaint(); return; }
    const double now = clockMs();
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
    if ((! guide && ! enabled()) || ! img.isValid() || getHeight() < 160) return;
    const double now = clockMs();
    const float t = (float) ((now - t0) / 1000.0);
    /* big: the figure is wider than the inspector, her sides and (on small screens) her legs are cut off */
    const float sc = (float) getWidth() * (male() ? 1.45f : 1.55f) / ((float) img.getWidth() * 0.84f);
    const float w = img.getWidth() * sc, h = img.getHeight() * sc;
    const float breathe = 1.0f + 0.006f * std::sin (t * MathConstants<float>::twoPi / 5.5f);
    const float sway = 1.4f * std::sin (t * MathConstants<float>::twoPi / 9.0f);
    const bool glitch = now < glitchUntil;
    float alpha = 0.42f + 0.03f * std::sin (t * 1.7f);
    if (glitch) alpha *= 0.55f + 0.45f * rnd.nextFloat();
    const float hover = 2.5f * std::sin (t * MathConstants<float>::twoPi / 6.5f);   /* she floats, barely */
    const float x = (getWidth() - w) * 0.5f + sway, y = 18.0f - img.getHeight() * 0.02f * sc - h * (breathe - 1.0f) + hover;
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
    drawFigure (g, img, dest, t, headEnd);
    /* a band of light sweeps up through her every few seconds */
    {
        const float period = 7.0f, ph = std::fmod (t, period) / period;
        if (ph < 0.45f)
        {
            const float by = dest.getBottom() - dest.getHeight() * (ph / 0.45f);
            Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (Rectangle<float> (dest.getX(), by - dest.getHeight() * 0.05f, dest.getWidth(), dest.getHeight() * 0.1f).toNearestInt());
            g.setOpacity (jmin (1.0f, alpha * 1.6f));
            drawFigure (g, img, dest, t, headEnd);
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
        drawFigure (g, img, dest.translated (glitchDx, 0), t, headEnd);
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

    /* D4WN speaks: glass box, cyan edge, the text types itself, then fades */
    if (line.isNotEmpty())
    {
        const double age = now - lineAt;
        const double typed = age / 1000.0 * 38.0;
        const double hold = guide ? 1.0e12 : questionIdx != -1 ? 30000.0 : (double) line.length() / 38.0 * 1000.0 + 8000.0;
        if (age > hold + 900.0) { line = {}; questionIdx = -1; for (auto& a : answer) a.setVisible (false); resized(); return; }
        const float fade = age > hold ? (float) (1.0 - (age - hold) / 900.0) : 1.0f;
        auto b = bubbleArea();
        Path box = theme::chamfer (b, 8.0f);
        g.setOpacity (1.0f);
        g.setColour (theme::GLOW.withAlpha (0.10f * fade));
        g.strokePath (box, PathStrokeType (5.0f));
        g.setColour (theme::dark (0xff081016).withAlpha (0.86f * fade));
        g.fillPath (box);
        g.setColour (theme::GLOW.withAlpha (0.8f * fade));
        g.strokePath (box, PathStrokeType (1.0f));
        auto tx = b.reduced (12, 8);
        g.setColour (theme::GLOW.withAlpha (fade));
        g.setFont (theme::font (10.0f));
        g.drawText ("//  D4WN", tx.removeFromTop (14), Justification::centredLeft);
        const int shown = jmin (line.length(), (int) typed);
        AttributedString as;
        as.append (line.substring (0, shown), theme::font (13.0f, false), theme::TEXT.withAlpha (fade));
        as.setWordWrap (AttributedString::byWord);
        TextLayout tl; tl.createLayout (as, tx.getWidth());
        tl.draw (g, tx.withHeight (tl.getHeight() + 2));
        if (shown < line.length() || std::fmod (age / 500.0, 2.0) < 1.0)
        {
            /* the cursor sits after the last typed letter */
            const auto lastLine = tl.getNumLines() > 0 ? &tl.getLine (tl.getNumLines() - 1) : nullptr;
            const float cx = tx.getX() + (lastLine != nullptr ? lastLine->getLineBoundsX().getEnd() : 0.0f) + 3.0f;
            const float cy = tx.getY() + (lastLine != nullptr ? lastLine->lineOrigin.y - lastLine->ascent : 0.0f);
            g.setColour (theme::GLOW.withAlpha (fade));
            g.fillRect (cx, cy + 1.0f, 6.0f, 13.0f);
        }
        if (questionIdx != -1 && shown >= line.length())
            for (auto& a : answer) if (! a.isVisible() && a.text.isNotEmpty()) a.setVisible (true);
    }
}

void Hologram::mouseUp (const MouseEvent& e)
{
    if (guide || questionIdx != -1 || e.mouseWasDraggedSinceMouseDown()) return;
    say (pick (nova::clicked, (int) std::size (nova::clicked), "clicked"));
}
