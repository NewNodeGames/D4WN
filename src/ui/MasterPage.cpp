/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
/* The MASTERING page in MIX: D4WN MASTER as six modules side by side (EQ, DYNAMICS, GLUE, EXCITER, WIDTH,
 * MAXIMIZER), one-click characters, a loudness target that D4WN reaches by itself while the song plays, and the
 * meters that matter (loudness, peak, gain reduction). */
#include "Views.h"
#include "../MasterPlugin.h"

using namespace theme;

namespace
{
    struct Def { int knob; const char* label; float lo, hi, reset; const char* unit; };
    const char* moduleNames[6] = { "EQ", "DYNAMICS", "GLUE", "EXCITER", "WIDTH", "MAXIMIZER" };
    const char* moduleSubs[6] = { "weight and air", "3 bands, each its own", "bus compressor, SSL style", "sparkle on top", "wide, bass stays mono", "loud, never clips" };
    const std::vector<std::vector<Def>> moduleKnobs = {
        { { MasterPlugin::lowEnd, "LOW END", -6, 6, 0, "dB" }, { MasterPlugin::air, "AIR", -6, 6, 0, "dB" } },
        { { MasterPlugin::dynamics, "AMOUNT", 0, 1, 0.3f, "%" } },
        { { MasterPlugin::glue, "AMOUNT", 0, 1, 0.3f, "%" } },
        { { MasterPlugin::exciter, "AMOUNT", 0, 1, 0.2f, "%" } },
        { { MasterPlugin::width, "WIDTH", 0, 2, 1.0f, "%" } },
        { { MasterPlugin::drive, "DRIVE", 0, 12, 3.0f, "dB" } } };
    const char* presetNames[5] = { "CLUB", "HIP HOP", "POP", "WARM", "OPEN" };
}

MasterPage::MasterPage (Session& se) : s (se)
{
    for (int m = 0; m < 6; ++m)
        for (auto& d : moduleKnobs[(size_t) m])
        {
            auto* k = knobs.add (new ArtKnob (64.0f, (uint32) (1300 + d.knob)));
            addAndMakeVisible (k);
            k->get = [this, d] { auto* mp = s.masterPlugin(); return mp != nullptr ? (mp->knob (d.knob).load() - d.lo) / (d.hi - d.lo) : 0.0f; };
            k->set = [this, d] (float v) { if (auto* mp = s.masterPlugin()) mp->set (d.knob, d.lo + v * (d.hi - d.lo)); };
            k->resetTo = (d.reset - d.lo) / (d.hi - d.lo);
            k->bipolar = d.lo < 0;
            k->text = [this, d] {
                auto* mp = s.masterPlugin();
                const float v = mp != nullptr ? mp->knob (d.knob).load() : 0.0f;
                return String (d.unit) == "%" ? String ((int) std::round (v * 100)) + " %" : (v > 0 ? "+" : "") + String (v, 1) + " dB";
            };
            knobModule.add (m);
            knobLabel.add (d.label);
        }
    for (int m = 0; m < 6; ++m)
    {
        auto* b = powers.add (new CapButton ("", (uint32) (1400 + m)));
        addAndMakeVisible (b);
        b->isOn = [this, m] { auto* mp = s.masterPlugin(); return mp != nullptr && mp->isOn (m); };
        b->onClick = [this, m] { if (auto* mp = s.masterPlugin()) { mp->setOn (m, ! mp->isOn (m)); repaint(); } };
        b->setTooltip (String ("Switch ") + moduleNames[m] + " on or off");
    }
    for (int i = 0; i < 5; ++i)
    {
        auto* b = presets.add (new CapButton (presetNames[i], (uint32) (1500 + i)));
        addAndMakeVisible (b);
        b->textHeight = 12.0f;
        b->isOn = [this, i] { return lastPreset == i; };
        b->onClick = [this, i] { if (auto* mp = s.masterPlugin()) { mp->preset (i); lastPreset = i; repaint(); } };
        b->setTooltip ("A starting point for this kind of music: then adjust to taste");
    }
    addAndMakeVisible (autoBtn);
    autoBtn.textHeight = 12.0f;
    autoBtn.isOn = [this] { return autoLoud; };
    autoBtn.onClick = [this] { autoLoud = ! autoLoud; };
    autoBtn.setTooltip ("Play the loudest part of the song: D4WN turns DRIVE until the target loudness is reached");
    /* BYPASS: before / after - the whole D4WN MASTER off and on, lit while you hear the mix without it */
    addAndMakeVisible (bypassBtn);
    bypassBtn.textHeight = 13.0f;
    bypassBtn.light = WARN;
    bypassBtn.isOn = [this] { auto* mp = s.masterPlugin(); return mp != nullptr && ! mp->isEnabled(); };
    bypassBtn.onClick = [this] {
        if (auto* mp = s.masterPlugin())
        {
            mp->setEnabled (! mp->isEnabled());
            s.say (mp->isEnabled() ? "AFTER: the master is on" : "BEFORE: the mix without the master (BYPASS)");
        }
        repaint();
    };
    bypassBtn.setTooltip ("BYPASS: hear the mix before and after the mastering - click again to go back");
    addAndMakeVisible (assistant);
    assistant.textHeight = 14.0f;
    assistant.isOn = [this] { auto* mp = s.masterPlugin(); return mp != nullptr && mp->isListening(); };
    assistant.onClick = [this] {
        auto* mp = s.masterPlugin();
        if (mp == nullptr) return;
        if (mp->isListening()) { mp->listen.active = false; assistantText = "Stopped."; return; }
        mp->startListening();
        scanLog.clear(); scanOpen = true; scanCloseAt = 0; scanStart = Time::getMillisecondCounterHiRes();
        scanLog.add ("SUBJECT ............... " + s.edit->getName().toUpperCase().substring (0, 22));
        if (! s.edit->getTransport().isPlaying()) s.edit->getTransport().play (false);
        assistantText = "Listening ... play the loudest, fullest part of your song.";
    };
    assistant.setTooltip ("D4WN listens to your mix for 15 seconds and sets every module for it, like a mastering engineer would start");
    addAndMakeVisible (back);
    back.onClick = [this] { if (onClose) onClose(); };
    for (auto* b : { &refLoad, &refAB, &phone }) { addAndMakeVisible (b); b->textHeight = 11.0f; }
    refLoad.onClick = [this] {
        refChooser = std::make_unique<FileChooser> ("A reference song", File::getSpecialLocation (File::userMusicDirectory), "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
        refChooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this] (const FileChooser& fc) {
            if (fc.getResult() == File()) return;
            if (auto* r = s.reference(); r != nullptr && r->load (fc.getResult())) { refLoad.text = "REF: " + r->name.toUpperCase().substring (0, 18); repaint(); }
        });
    };
    refLoad.setTooltip ("Load a finished song you like: compare your master with it at the same loudness");
    refAB.isOn = [this] { auto* r = s.reference(); return r != nullptr && r->listenRef.load(); };
    refAB.onClick = [this] {
        auto* r = s.reference();
        if (r == nullptr || ! r->loaded()) { refLoad.onClick(); return; }
        r->listenRef = ! r->listenRef.load();
        refAB.text = r->listenRef.load() ? "B: REFERENCE" : "A: MIX";
        repaint();
    };
    refAB.setTooltip ("A: your mix  |  B: the reference, matched to your loudness (never in an export)");
    phone.onClick = [this] {
        if (auto* p = s.streamPlugin()) openPluginWindow (*p);
        else AlertWindow::showMessageBoxAsync (MessageBoxIconType::InfoIcon, "PHONE", "Listen on your phone with STR34M1X: install it in P0RT4L, D4WN puts it on the master by itself. Then PHONE shows its QR code.");
    };
    phone.setTooltip ("Hear the mix on your phone (STR34M1X: scan the QR code)");
    for (int i = 0; i < 3; ++i)
    {
        auto* b = targets.add (new CapButton (i == 0 ? "-14 STREAMING" : i == 1 ? "-10 LOUD" : "-8 CLUB", (uint32) (1600 + i)));
        addAndMakeVisible (b);
        b->textHeight = 11.0f;
        b->isOn = [this, i] { return target == (i == 0 ? -14.0f : i == 1 ? -10.0f : -8.0f); };
        b->onClick = [this, i] { target = i == 0 ? -14.0f : i == 1 ? -10.0f : -8.0f; for (auto* t : targets) t->repaint(); };
    }
    startTimerHz (15);
    addMouseListener (this, true);   /* a click anywhere on the scan closes it, knobs underneath included */
}

void MasterPage::timerCallback()
{
    if (! isShowing()) return;
    auto* mp = s.masterPlugin();
    if (mp != nullptr && mp->isListening())
    {
        const double secs = mp->listen.seconds.load();
        if (secs >= listenSeconds)
        {
            auto sug = mp->finishListening (lastPreset, target);
            scanUpdate (secs, true, &sug);
            autoLoud = true;    /* fine-tune the loudness from here while the song plays */
            auto db = [] (float v) { return (v > 0 ? "+" : "") + String (v, 1) + " dB"; };
            assistantText = "Done. Your mix: " + String (sug.measuredLoud, 1) + " LUFS, dynamics " + String (sug.crestDb, 1) + " dB."
                          + "  Set: low end " + db (sug.lowEnd) + ", air " + db (sug.air) + ", dynamics " + String ((int) (sug.dynamics * 100)) + " %, glue "
                          + String ((int) (sug.glue * 100)) + " %, exciter " + String ((int) (sug.exciter * 100)) + " %, width " + String ((int) (sug.width * 100))
                          + " %, drive " + db (sug.drive) + (sug.bassSideRatio > 0.2f ? ".  Note: your bass is wide, WIDTH keeps it mono now." : ".");
        }
        else scanUpdate (secs, false, nullptr);
        if (secs < listenSeconds) assistantText = "Listening ... " + String ((int) secs) + " / " + String ((int) listenSeconds) + " s  -  play the loudest, fullest part of your song.";
        repaint (getLocalBounds().withTrimmedTop (90).withHeight (40));
    }
    if (mp != nullptr && autoLoud && ! mp->isListening() && s.edit->getTransport().isPlaying())
    {
        /* creep DRIVE towards the target loudness, a little at a time */
        const float loud = mp->meters.loudness.load();
        if (loud > -60.0f)
        {
            const float diff = target - loud;
            if (std::abs (diff) > 0.5f) mp->set (MasterPlugin::drive, jlimit (0.0f, 12.0f, mp->knob (MasterPlugin::drive).load() + jlimit (-0.3f, 0.3f, diff * 0.1f)));
        }
    }
    repaint (meterArea().expanded (4));
    for (auto* k : knobs) k->repaint();
    if (scanOpen)
    {
        if (scanCloseAt > 0 && Time::getMillisecondCounterHiRes() > scanCloseAt) { scanOpen = false; repaint(); }
        else repaint (scanArea().expanded (2));
    }
}

/* what D4WN hears, said the way a scanner would: one finding after another while it listens */
void MasterPage::scanUpdate (double secs, bool done, const MasterSuggestion* final)
{
    auto* mp = s.masterPlugin();
    if (mp == nullptr) return;
    MasterSuggestion sug = final != nullptr ? *final : suggestMaster (mp->listen, lastPreset, target);
    const bool heard = final != nullptr || mp->listen.count >= 1000;
    const char* targetName = target <= -13.0f ? "STREAMING" : target <= -9.5f ? "LOUD" : "CLUB";
    auto line = [] (const String& name, const String& value) { return name + " " + String::repeatedString (".", jmax (2, 22 - name.length())) + " " + value; };
    StringArray want;
    want.add (scanLog[0]);
    want.add (line ("SCANNING", (done ? String ("00:") + String ((int) listenSeconds).paddedLeft ('0', 2) + "  COMPLETE" : String ("00:") + String ((int) secs).paddedLeft ('0', 2))));
    const double step = listenSeconds / 8.0;
    auto db = [] (float v) { return (v > 0 ? "+" : "") + String (v, 1) + " dB"; };
    if (heard && (done || secs > step * 1))
        want.add (line ("LOW END", sug.lowEnd > 1.0f ? "THIN   " + db (sug.lowEnd) : sug.lowEnd < -1.0f ? "HEAVY  " + db (sug.lowEnd) : String ("BALANCED")));
    if (heard && (done || secs > step * 2))
        want.add (line ("SIDES BELOW 120 HZ", sug.bassSideRatio > 0.2f ? String ("WIDE - WILL BE MONO") : String ("CLEAN")));
    if (heard && (done || secs > step * 3))
        want.add (line ("TOP END", sug.air > 1.0f ? "DULL   " + db (sug.air) : sug.air < -1.0f ? "HARSH  " + db (sug.air) : String ("OPEN")));
    if (heard && (done || secs > step * 4))
        want.add (line ("DYNAMICS", String (sug.crestDb, 1) + " dB  " + (sug.crestDb > 12.0f ? "WIDE OPEN" : sug.crestDb > 7.0f ? "ALIVE" : "SQUASHED")));
    if (heard && (done || secs > step * 5))
        want.add (line ("LOUDNESS", String (sug.measuredLoud, 1) + " LUFS"));
    if (heard && (done || secs > step * 6))
        want.add (line ("TARGET (" + String (targetName) + ")", String (target, 1) + " LUFS"));
    if (done)
    {
        const float need = target - sug.measuredLoud;
        want.add (line ("VERDICT", need > 1.0f ? "HUMAN. NEEDS " + String (roundToInt (need)) + " dB." : need < -1.0f ? String ("HUMAN. ALREADY LOUD.") : String ("HUMAN. ON TARGET.")));
        want.add (line ("APPLYING", "LOW END, AIR, GLUE, DRIVE"));
        want.add ("DONE.");
        scanCloseAt = Time::getMillisecondCounterHiRes() + 9000.0;
    }
    if (! heard && ! done) want.add ("PLAY THE LOUDEST PART OF YOUR SONG");
    if (want.size() != scanLog.size() || want[want.size() - 1].substring (0, 10) != scanLog[scanLog.size() - 1].substring (0, 10)) scanTypedAt = Time::getMillisecondCounterHiRes();
    scanLog = want;
}

Rectangle<int> MasterPage::scanArea() const
{
    auto r = moduleArea (0).getUnion (moduleArea (5));
    const int h = jmin (getHeight() - r.getY() - 20, 310);   /* may reach over the meters below */
    return Rectangle<int> (0, r.getY() - 6, jmin (r.getWidth() - 40, 620), h).withCentre ({ r.getCentreX(), r.getY() - 6 + h / 2 });
}

void MasterPage::mouseDown (const MouseEvent& e)
{
    if (scanOpen && scanArea().contains (e.getEventRelativeTo (this).getPosition())) { scanOpen = false; repaint(); }
}

Rectangle<int> MasterPage::moduleArea (int m) const
{
    auto r = getLocalBounds().reduced (16).withTrimmedTop (150);
    const int w = (r.getWidth() - 5 * 10) / 6;
    return { r.getX() + m * (w + 10), r.getY(), w, jmin (300, r.getHeight()) };
}

Rectangle<int> MasterPage::meterArea() const
{
    auto r = getLocalBounds().reduced (16);
    return r.withTop (moduleArea (0).getBottom() + 16).withHeight (jmin (120, r.getBottom() - moduleArea (0).getBottom() - 16));
}

void MasterPage::resized()
{
    auto head = getLocalBounds().reduced (16).removeFromTop (40);
    /* the title keeps its room; the buttons get narrower on a small screen */
    const float k = jlimit (0.55f, 1.0f, (float) (head.getWidth() - 200) / 640.0f);
    auto wd = [k] (int w) { return roundToInt ((float) w * k); };
    back.setBounds (head.removeFromRight (wd (90)));
    head.removeFromRight (wd (16));
    for (int i = 2; i >= 0; --i) { targets[i]->setBounds (head.removeFromRight (wd (118))); head.removeFromRight (4); }
    head.removeFromRight (wd (8));
    autoBtn.setBounds (head.removeFromRight (wd (150)));
    for (auto* b : { (CapButton*) &autoBtn, (CapButton*) &back }) b->textHeight = k < 0.85f ? 10.0f : 12.0f;
    for (auto* b : targets) b->textHeight = k < 0.85f ? 9.5f : 11.0f;
    showSubTitle = head.getWidth() > 340;
    /* three rows, so nothing runs under anything on a narrow screen: targets / CHARACTER / reference and listening */
    auto arow = getLocalBounds().reduced (16).withTrimmedTop (96).removeFromTop (34);
    assistant.setBounds (arow.removeFromRight (230));
    arow.removeFromRight (8);
    bypassBtn.setBounds (arow.removeFromRight (110));
    arow.removeFromRight (10);
    phone.setBounds (arow.removeFromRight (80));
    arow.removeFromRight (6);
    refAB.setBounds (arow.removeFromRight (130));
    arow.removeFromRight (6);
    refLoad.setBounds (arow.removeFromRight (190));
    auto row = getLocalBounds().reduced (16).withTrimmedTop (54).removeFromTop (34);
    row.removeFromLeft (110);
    const int pw = jmin (96, (row.getWidth() - 6 * jmax (0, presets.size() - 1)) / jmax (1, presets.size()));
    for (auto* b : presets) { b->setBounds (row.removeFromLeft (pw)); row.removeFromLeft (6); }

    for (int m = 0; m < 6; ++m)
    {
        auto a = moduleArea (m);
        powers[m]->setBounds (a.getRight() - 34, a.getY() + 7, 24, 20);
        Array<ArtKnob*> mine;
        for (int i = 0; i < knobs.size(); ++i) if (knobModule[i] == m) mine.add (knobs[i]);
        /* the knobs side by side under the module's name, each with its name above it (never on the knob) */
        auto kArea = a.withTrimmedTop (42).withTrimmedBottom (14).reduced (8, 0);   /* the value under the knob stays inside the frame */
        const int kw = kArea.getWidth() / jmax (1, mine.size());
        for (int i = 0; i < mine.size(); ++i)
        {
            auto cell = kArea.withX (kArea.getX() + i * kw).withWidth (kw);
            const int sz = jlimit (30, 96, jmin (cell.getWidth() - 8, cell.getHeight() - 16));
            /* name + knob as one block, in the middle of the room under the module's header */
            const int blockY = cell.getY() + jmax (0, (cell.getHeight() - (sz + 16)) / 2) + 16;
            mine[i]->setBounds (cell.withY (blockY).withHeight (sz).withSizeKeepingCentre (jmax (sz, 70), sz));
        }
    }
}

void MasterPage::paint (Graphics& g)
{
    g.fillAll (BG);
    auto head = getLocalBounds().reduced (16).removeFromTop (40).toFloat();
    g.setColour (TEXT);
    auto f = mono (24.0f); f.setExtraKerningFactor (0.08f);
    g.setFont (f);
    g.drawText ("MASTERING", head.removeFromLeft (190), Justification::centredLeft);
    if (showSubTitle) print (g, "D4WN MASTER", head.withWidth (140), Justification::centredLeft, 12.0f, DIM);
    print (g, "CHARACTER", Rectangle<float> (16, 54 + 16, 100, 34), Justification::centredLeft, 11.0f, DIM);
    if (assistantText.isNotEmpty())
        print (g, assistantText, Rectangle<float> (16, 112, (float) refLoad.getX() - 28, 34), Justification::centredLeft, 11.0f, GLOW.withAlpha (0.9f), 2);

    auto* mp = s.masterPlugin();
    for (int m = 0; m < 6; ++m)
    {
        auto a = moduleArea (m).toFloat();
        const bool on = mp != nullptr && mp->isOn (m);
        g.setColour (COAT);
        g.fillRoundedRectangle (a, 8);
        g.setColour (on ? GLOW.withAlpha (0.5f) : LINE);
        g.drawRoundedRectangle (a.reduced (0.5f), 8, 1.0f);
        print (g, moduleNames[m], a.reduced (14, 0).withY (a.getY() + 7).withHeight (20), Justification::centredLeft, 14.0f, on ? TEXT : DIM);
        print (g, moduleSubs[m], a.reduced (14, 0).withY (a.getY() + 25).withHeight (14), Justification::centredLeft, 10.5f, DIM);
    }
    for (int i = 0; i < knobs.size(); ++i)
    {
        auto kb = knobs[i]->getBounds().toFloat();
        print (g, knobLabel[i], kb.withY (kb.getY() - 15).withHeight (14).expanded (10, 0), Justification::centred, 10.5f, DIM);
    }

    /* meters: loudness against the target, peak, gain reduction */
    auto m = meterArea().toFloat();
    if (m.getHeight() < 40 || mp == nullptr) return;
    g.setColour (COAT);
    g.fillRoundedRectangle (m, 8);
    const float loud = mp->meters.loudness.load(), peak = mp->meters.peakDb.load(), gr = mp->meters.gainReductionDb.load();
    auto cols = m.reduced (20, 14);
    const float w = cols.getWidth() / 3;
    auto draw = [&] (int i, const String& name, const String& value, Colour c) {
        auto r = cols.withX (cols.getX() + i * w).withWidth (w);
        print (g, name, r.removeFromTop (16), Justification::centredLeft, 10.5f, DIM);
        glowText (g, value, r.withHeight (40), Justification::centredLeft, 30.0f, c);
    };
    draw (0, "LOUDNESS (LUFS)  target " + String ((int) target), loud < -60 ? String ("--") : String (loud, 1), std::abs (loud - target) < 1.0f ? GLOW : WARN);
    draw (1, "PEAK (dBFS)", peak < -60 ? String ("--") : String (peak, 1), peak > -3.1f ? WARN : GLOW);
    draw (2, "LIMITER", gr < 0.05f ? String ("0.0") : "-" + String (gr, 1), gr > 6 ? WARN : GLOW);

}

void MasterPage::paintOverChildren (Graphics& g)
{
    if (scanOpen)
    {
        /* the scan: the modules dim, a terminal on top; the newest line types itself */
        g.setColour (Colour (0xcc050607));
        g.fillRect (moduleArea (0).getUnion (moduleArea (5)).toFloat().expanded (4));
        auto a = scanArea().toFloat();
        g.setColour (theme::dark (0xff060809));
        g.fillRoundedRectangle (a, 6);
        g.setColour (GLOW.withAlpha (0.25f));
        g.drawRoundedRectangle (a.reduced (0.5f), 6, 1.0f);
        auto txt = a.reduced (22, 14);
        g.setFont (mono (14.5f));
        const double since = Time::getMillisecondCounterHiRes() - scanTypedAt;
        for (int i = 0; i < scanLog.size() && txt.getHeight() > 20; ++i)
        {
            String l = scanLog[i];
            const bool newest = i == scanLog.size() - 1;
            if (newest) l = l.substring (0, jmax (1, (int) (since / 22.0)));
            const bool verdict = l.startsWith ("VERDICT") || l.startsWith ("DONE");
            const bool value = l.contains ("HEAVY") || l.contains ("THIN") || l.contains ("DULL") || l.contains ("HARSH") || l.contains ("WIDE -") || l.contains ("SQUASHED");
            const Colour ink = verdict ? TEXT : value ? Colour (0xffd9a441) : GLOW.withAlpha (0.85f);
            g.setColour (ink);
            auto row = txt.removeFromTop (22);
            /* name, dots up to a fixed column, the value there - so the values line up */
            const int dots = l.indexOf (" ..");
            if (dots > 0)
            {
                const String name = l.substring (0, dots), value = l.substring (dots).trimCharactersAtStart (" .");
                const float col = row.getX() + 230.0f;
                g.drawText (name, row, Justification::centredLeft);
                const float nameW = GlyphArrangement::getStringWidth (g.getCurrentFont(), name + " ");
                String d;
                while (GlyphArrangement::getStringWidth (g.getCurrentFont(), d + ".") < col - row.getX() - nameW - 8) d << ".";
                g.setColour (ink.withMultipliedAlpha (0.45f));
                g.drawText (d, row.withTrimmedLeft (nameW), Justification::centredLeft);
                g.setColour (ink);
                g.drawText (value, row.withLeft (col), Justification::centredLeft);
            }
            else g.drawText (l, row, Justification::centredLeft);
        }
        if (std::fmod (Time::getMillisecondCounterHiRes(), 500.0) < 280.0) { g.setColour (GLOW.withAlpha (0.8f)); g.fillRect (txt.getX(), txt.getY() + 4, 9.0f, 15.0f); }
        print (g, "click to close", a.removeFromBottom (18).reduced (10, 0), Justification::centredRight, 9.0f, DIM);
        theme::glass (g, a);
    }
}
