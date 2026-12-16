/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
#include "Views.h"

using namespace theme;

/* =========================================================================== ChannelRack === */
ChannelRack::ChannelRack (Session& se) : s (se)
{
    addChildComponent (trig);
    trig.onSelectLane = [this] (int ch) { selectLane (ch); };
    trig.onPreview = [this] (int ch) { preview (ch); };
    for (auto* b : { &steps16, &steps32, &clear, &random, &addCh }) { addAndMakeVisible (b); b->textHeight = 11.0f; }
    auto numSteps = [this] { auto* c = s.stepClip(); return c != nullptr ? c->getPattern (0).getNumNotes() : 16; };
    steps16.isOn = [numSteps] { return numSteps() == 16; };
    steps32.isOn = [numSteps] { return numSteps() == 32; };
    auto setSteps = [this] (int n) {
        if (auto* c = s.stepClip()) { auto p = c->getPattern (0); p.setNumNotes (n); s.changed(); }
    };
    steps16.onClick = [setSteps] { setSteps (16); };
    steps32.onClick = [setSteps] { setSteps (32); };
    steps64.isOn = [numSteps] { return numSteps() == 64; };
    steps128.isOn = [numSteps] { return numSteps() == 128; };
    steps64.onClick = [this, setSteps] { setSteps (64); viewPage = 0; resized(); };
    steps128.onClick = [this, setSteps] { setSteps (128); viewPage = 0; resized(); };
    for (auto* b : { &steps64, &steps128 }) { addAndMakeVisible (b); b->textHeight = 11.0f; }
    steps64.setTooltip ("64 steps: four bars, in pages (buttons under the steps)");
    steps128.setTooltip ("128 steps: eight bars, in pages (buttons under the steps)");
    for (int i = 0; i < 8; ++i)
    {
        addChildComponent (pageBtn[i]);
        pageBtn[i].textHeight = 11.0f;
        pageBtn[i].isOn = [this, i] { return viewPage == i; };
        pageBtn[i].onClick = [this, i] { viewPage = i; repaint(); };
        pageBtn[i].setTooltip ("Page " + String (i + 1) + " of the pattern (the page that plays has a *)");
    }
    clear.onClick  = [this] { if (auto* c = s.stepClip()) { c->getPattern (0).clear(); repaint(); } };
    random.onClick = [this] { if (auto* c = s.stepClip()) { c->getPattern (0).randomiseSteps(); repaint(); } };
    addCh.onClick  = [this] {
        /* no beat yet (a song started with a synth only): + CHANNEL makes the BEAT track with its kit first */
        if (s.beatTrack() == nullptr) { s.addBeatTrack(); s.say ("BEAT track made - 8 lanes with the D4WN KIT, click the steps"); s.changed(); return; }
        if (s.stepClip() == nullptr) { s.setUpBeatTrack (*s.beatTrack()); s.changed(); return; }
        auto* c = s.stepClip();
        if (c->getChannels().size() >= 16) { s.say ("The rack holds 16 lanes"); return; }
        const int i = c->getChannels().size();
        c->insertNewChannel (i);
        if (auto* ch = c->getChannels()[i])
        {
            ch->noteNumber = s.freeLaneNote();
            ch->name = "Channel " + String (i + 1);
        }
        s.changed();
    };
    for (int i = 0; i < 6; ++i)
    {
        addAndMakeVisible (laneBtn[i]);
        laneBtn[i].textHeight = 11.0f;
        laneBtn[i].isOn = [this, i] { return lane == i; };
        laneBtn[i].onClick = [this, i] { lane = i; for (auto& b : laneBtn) b.repaint(); repaint(); };
    }
    lane = jlimit (0, 3, SystemStats::getEnvironmentVariable ("D4WN_LANE", "0").getIntValue());   /* for screenshots */
    for (auto* b : { &panelBtn, &playlistBtn, &clearStep }) { addAndMakeVisible (b); b->textHeight = 11.0f; }
    panelBtn.isOn = [this] { return panelOpen; };
    panelBtn.onClick = [this] { panelOpen = ! panelOpen; resized(); repaint(); };
    panelBtn.setTooltip ("Show or hide the step panel on the right");
    playlistBtn.isOn = [this] { return playlistShown && playlistShown(); };
    playlistBtn.onClick = [this] { if (onTogglePlaylist) onTogglePlaylist(); };
    playlistBtn.setTooltip ("Show or hide the playlist below");
    clearStep.onClick = [this] { if (auto* c = s.stepClip()) { c->getPattern (0).setNote (selCh, selSt, false); s.removeLocks (selCh, selSt); repaint(); } };
    struct K { ArtKnob* k; int which; const char* tip; };
    for (auto [k, which, tip] : { K { &stepVel, 1, "Velocity of this step" }, K { &stepChance, 2, "Chance: how often this step plays" }, K { &stepLen, 3, "Length of this step" } })
    {
        addAndMakeVisible (k);
        k->get = [this, which] { return laneValue (selCh, selSt, which); };
        k->set = [this, which] (float v) {
            if (auto* c = s.stepClip()) { auto p = c->getPattern (0); if (! p.getNote (selCh, selSt)) p.setNote (selCh, selSt, true); }
            setLaneValue (selCh, selSt, which, v); repaint(); };
        k->resetTo = which == 3 ? 0.5f : 1.0f;
        k->text = [this, which] {
            const float v = laneValue (selCh, selSt, which);
            return which == 1 ? String ((int) std::round (v * 127)) : which == 2 ? String ((int) std::round (v * 100)) + " %" : String (v * 2.0f, 2) + " st";
        };
        k->setTooltip (tip);
    }
    for (int i = 0; i < 9; ++i)
    {
        auto* k = lockKnobs.add (new ArtKnob (40.0f, (uint32) (1200 + i)));
        addAndMakeVisible (k);
        k->get = [this, i] {
            auto* ap = lockParam (i);
            if (ap == nullptr) return 0.0f;
            if (auto v = s.lockAt (selCh, selSt, ap->paramID)) return *v;
            auto r = ap->getValueRange();
            return (ap->getCurrentBaseValue() - r.getStart()) / jmax (0.0001f, r.getLength());
        };
        k->set = [this, i] (float v) { if (auto* ap = lockParam (i)) { s.setLock (selCh, selSt, ap->paramID, v); repaint(); } };
        k->onRightClick = [this, i] { if (auto* ap = lockParam (i)) { s.removeLock (selCh, selSt, ap->paramID); repaint(); } };
        k->text = [this, i] { auto* ap = lockParam (i); return ap != nullptr && s.lockAt (selCh, selSt, ap->paramID) ? String ("LOCK") : String(); };
        k->setTooltip ("Turn: lock this knob on the step  |  right-click: remove the lock  |  double-click: back to the middle");
    }
    for (auto* b : { &kitBtn, &pagePrev, &pageNext }) { addAndMakeVisible (b); b->textHeight = 11.0f; }
    kitBtn.onClick = [this] {
        PopupMenu m;
        m.addItem ("D4WN kit (built-in)", [this] { s.setBeatInstrument (nullptr); lockPage = 0; resized(); repaint(); });
        auto swtd = s.swtdInstruments();
        if (! swtd.isEmpty()) m.addSectionHeader ("SWTD DRUM MACHINES AND SYNTHS");
        for (auto& d : swtd) m.addItem (d.name, [this, d] { s.setBeatInstrument (&d); lockPage = 0; resized(); repaint(); });
        if (swtd.isEmpty()) m.addItem ("No SWTD instruments found yet (P0RT4L installs them)", false, false, [] {});
        if (s.linked())
        {
            m.addSeparator();
            m.addItem ("SWTD LINK: take the machine's pattern", [this] { if (s.connectLink (true)) { s.changed(); repaint(); } });
        }
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (kitBtn));
    };
    addAndMakeVisible (lockSearch);
    lockSearch.setFont (font (13.0f, false));
    lockSearch.setTextToShowWhenEmpty ("Find a knob, e.g. BD, decay, filter ...", DIM);
    lockSearch.setColour (TextEditor::backgroundColourId, WELL);
    lockSearch.setColour (TextEditor::outlineColourId, LINE_HI);
    lockSearch.setColour (TextEditor::focusedOutlineColourId, GLOW);
    lockSearch.setIndents (6, 4);
    lockSearch.onTextChange = [this] { lockPage = 0; resized(); repaint(); };
    kitBtn.setTooltip ("What plays the BEAT track: the built-in kit or one of the SWTD drum machines (then its knobs can be locked per step)");
    pagePrev.onClick = [this] { lockPage = jmax (0, lockPage - 1); resized(); repaint(); };
    pageNext.onClick = [this] { if ((lockPage + 1) * 9 < lockList().size()) ++lockPage; resized(); repaint(); };
    laneBtn[1].setTooltip ("Velocity per step: drag up and down on a step");
    laneBtn[2].setTooltip ("Chance per step: how often it plays (Elektron's trig probability)");
    laneBtn[3].setTooltip ("Length per step: short blips to long notes");
    laneBtn[4].setTooltip ("Pan per step (D4WN KIT): the middle is the lane's own pan, up = right, down = left");
    laneBtn[5].setTooltip ("Pitch per step (D4WN KIT): the middle is the lane's own tune, up to an octave up or down");
    steps16.setTooltip ("16 steps: one bar of 16ths");
    steps32.setTooltip ("32 steps: two bars");
    random.setTooltip ("Throw the dice on the whole pattern");
    addChildComponent (makeBeat);
    makeBeat.textHeight = 13.0f;
    makeBeat.onClick = [this] { if (addCh.onClick) addCh.onClick(); };
    makeBeat.setTooltip ("Make the BEAT track: a drum rack with a kit of 8 sounds");
    addCh.setTooltip ("Add a channel (no BEAT track yet: makes one); right-click a name to load a sample");
    /* RACKS (FL Studio's drum racks): switch between racks, a new one, every drum on its own channel */
    addAndMakeVisible (racksBtn);
    racksBtn.textHeight = 11.0f;
    racksBtn.setTooltip ("RACKS: another drum rack with its own kit and pattern, switch racks, or put every drum on its own mixer channel");
    racksBtn.onClick = [this] {
        PopupMenu m;
        for (auto* t : s.tracks())
            if (s.isRack (*t)) m.addItem (t->getName(), true, t == s.beatTrack(), [this, t] { s.selectTrack (t); s.changed(); });
        m.addSeparator();
        m.addItem ("+ New drum rack", [this] { s.newDrumRack(); });
        m.addItem ("Every drum to its own channel (in a group)", s.stepClip() != nullptr && s.stepClip()->getChannels().size() > 1, false, [this] { s.rackToChannels(); });
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (racksBtn));
    };
    const char* tabTips[4] = { "STEP: velocity, chance, length and sound locks of the selected step",
                               "SAMPLE: the selected lane's sample - region, reverse, tune, slicer",
                               "SHAPE: envelope, filter and drive of the selected lane",
                               "PLAY: choke group, one shot / gate, swing, duplicate, own track" };
    for (int i = 0; i < 4; ++i)
    {
        addAndMakeVisible (tabBtn[i]);
        tabBtn[i].textHeight = 11.0f;
        tabBtn[i].setTooltip (tabTips[i]);
        tabBtn[i].isOn = [this, i] { return tab == i; };
        tabBtn[i].onClick = [this, i] {
            tab = i;
            if (i > 0) { s.ensureKit(); lanePanel->page = i; lanePanel->update(); }
            for (auto& b : tabBtn) b.repaint();
            resized(); repaint(); };
    }
    lanePanel = std::make_unique<LanePanel> (s);
    lanePanel->lane = [this] { return selCh; };
    lanePanel->onLoad = [this] { chooseSample (selCh); };
    lanePanel->onSlice = [this] (const File& f) { SliceDialog::open (s, f); };
    addChildComponent (*lanePanel);
    s.addChangeListener (this);
    rebuild();
    startTimerHz (30);
}

ChannelRack::~ChannelRack() { s.removeChangeListener (this); }

void ChannelRack::changeListenerCallback (ChangeBroadcaster*)
{
    for (auto* b : { &steps16, &steps32, &steps64, &steps128 }) b->setVisible (true);   /* the pattern length: in BEGINNER too */
    addCh.setVisible (s.pro());
    for (auto& b : laneBtn) b.setVisible (s.pro());
    if (! s.pro()) lane = 0;
    s.pushStepExtras();
    rebuild();
    repaint();
}

void ChannelRack::rebuild()
{
    auto* c = s.stepClip();
    const int n = c != nullptr ? c->getChannels().size() : 0;
    if (knobs.size() == n) { resized(); return; }
    knobs.clear();
    for (int i = 0; i < n; ++i)
    {
        auto* k = knobs.add (new ArtKnob (30.0f, (uint32) (900 + i * 37)));
        k->get = [this, i] { auto* cl = s.stepClip(); auto* ch = cl != nullptr ? cl->getChannels()[i] : nullptr; return ch != nullptr ? (float) ch->noteValue.get() / 127.0f : 0.0f; };
        k->set = [this, i] (float v) { if (auto* cl = s.stepClip()) if (auto* ch = cl->getChannels()[i]) ch->noteValue = (int) std::round (v * 127); };
        k->resetTo = (float) te::StepClip::defaultNoteValue / 127.0f;
        k->setTooltip ("Velocity of this channel");
        addAndMakeVisible (k);
    }
    resized();
}

void ChannelRack::resized()
{
    auto area = getLocalBounds();
    if (panelOpen) area.removeFromRight (panelW);
    auto head = area.removeFromTop (headH).reduced (10, 8);
    head.removeFromLeft (nameW + knobW + 10);
    for (auto* b : { &steps16, &steps32, &steps64, &steps128 }) { b->setBounds (head.removeFromLeft (b == &steps128 ? 44 : 38)); head.removeFromLeft (4); }
    head.removeFromLeft (10);
    for (auto* b : { &clear, &random }) { b->setBounds (head.removeFromLeft (70)); head.removeFromLeft (4); }
    head.removeFromLeft (10);
    for (int i = 0; i < 6; ++i) { laneBtn[i].setBounds (head.removeFromLeft (i == 1 ? 80 : i >= 4 ? 52 : 66)); head.removeFromLeft (2); }
    makeBeat.setVisible (s.stepClip() == nullptr);
    makeBeat.setBounds (getLocalBounds().withSizeKeepingCentre (160, 44).withY (headH + 130));
    playlistBtn.setBounds (head.removeFromRight (84));
    head.removeFromRight (4);
    panelBtn.setBounds (head.removeFromRight (96));
    head.removeFromRight (4);
    addCh.setBounds (head.removeFromRight (96));
    head.removeFromRight (4);
    racksBtn.setBounds (head.removeFromRight (76));

    rowH = 32;
    for (int i = 0; i < knobs.size(); ++i)
        knobs[i]->setBounds (nameW + 6, headH + i * rowH, knobW - 6, rowH);
    {
        const int np = numPages();
        viewPage = jlimit (0, np - 1, viewPage);
        auto pr = Rectangle<int> (nameW + knobW + 14, headH + knobs.size() * rowH + 8, 40 * 8, 26);
        for (int i = 0; i < 8; ++i) { pageBtn[i].setVisible (i < np && np > 1); pageBtn[i].setBounds (pr.removeFromLeft (36)); pr.removeFromLeft (4); }
    }

    /* SEQ under the lanes, where there is room for it */
    {
        auto* sc = s.stepClip();
        const int lanesBottom = headH + knobs.size() * rowH + (numPages() > 1 ? 42 : 12);
        auto tr = Rectangle<int> (10, lanesBottom, getWidth() - (panelOpen ? panelW : 0) - 20, jmin (190, getHeight() - lanesBottom - 10));
        trig.setVisible (sc != nullptr && tr.getHeight() >= 120);
        trig.setBounds (tr.withWidth (jmin (tr.getWidth(), 1200)));
    }
    auto p = panelArea().reduced (18, 0);
    {
        auto tr = p.withTop (10).withHeight (28);
        const int tw = (tr.getWidth() - 6) / 4;
        for (auto& b : tabBtn) { b.setVisible (false); b.setBounds (tr.removeFromLeft (tw)); tr.removeFromLeft (2); }   /* the lane pages are in the INSPECTOR */
    }
    const bool has = s.stepClip() != nullptr;   /* no beat yet: no step panel, only + BEAT */
    for (auto* b : { &clear, &random, &panelBtn }) b->setVisible (has);
    lanePanel->setVisible (has && panelOpen && tab > 0);
    if (has && panelOpen && tab > 0) lanePanel->setBounds (p.withTop (tabsH + 12).withBottom (getHeight() - 10));
    const bool stepPage = has && panelOpen && tab == 0;
    for (auto* k : { &stepVel, &stepChance, &stepLen }) k->setVisible (stepPage);
    clearStep.setVisible (stepPage);
    if (stepPage)
    {
        auto row = p.withTop (110 + tabsH).withHeight (84);
        const int kw = row.getWidth() / 3;
        stepVel.setBounds (row.removeFromLeft (kw));
        stepChance.setBounds (row.removeFromLeft (kw));
        stepLen.setBounds (row);
        clearStep.setBounds (p.withTop (getHeight() - 52).withHeight (32).removeFromLeft (120));
        auto lk = p.withTop (lockSectionY());
        auto kitRow = lk.removeFromTop (30);
        pageNext.setBounds (kitRow.removeFromRight (28));
        kitRow.removeFromRight (2);
        pagePrev.setBounds (kitRow.removeFromRight (28));
        kitRow.removeFromRight (8);
        kitBtn.setBounds (kitRow);
        lk.removeFromTop (6);
        lockSearch.setBounds (lk.removeFromTop (28));
        lk.removeFromTop (24);
        const int cw = lk.getWidth() / 3;
        for (int i = 0; i < 9; ++i)
        {
            auto* k = lockKnobs[i];
            auto cellR = Rectangle<int> (lk.getX() + (i % 3) * cw, lk.getY() + (i / 3) * 78, cw, 62);
            k->setBounds (cellR.withTrimmedTop (0).withHeight (52));
            k->setVisible (lockParam (i) != nullptr && cellR.getBottom() < getHeight() - 60);
        }
    }
    else for (auto* k : lockKnobs) k->setVisible (false);
    for (auto* b : { &kitBtn, &pagePrev, &pageNext }) b->setVisible (stepPage);
    lockSearch.setVisible (stepPage && s.beatInstrument() != nullptr && s.beatInstrument()->getNumAutomatableParameters() > 0);
}

Rectangle<float> ChannelRack::nameRect (int ch) const
{
    return { 10.0f, (float) (headH + ch * rowH) + 3.0f, (float) nameW - 10.0f, (float) rowH - 6.0f };
}

int ChannelRack::perPage() const
{
    const int room = getWidth() - panelArea().getWidth() - (nameW + knobW + 14) - 10;
    return room >= 32 * stepW + 7 * groupGap ? 32 : 16;
}

int ChannelRack::numPages() const
{
    auto* c = s.stepClip();
    const int n = c != nullptr ? c->getPattern (0).getNumNotes() : 16;
    return jlimit (1, 8, (n + perPage() - 1) / perPage());
}

Rectangle<float> ChannelRack::padRect (int ch, int step, int numSteps) const
{
    const int pp = perPage();
    if (numSteps > pp)   /* more steps than fit: only the steps of the page in view have a pad */
    {
        if (step / pp != viewPage) return {};
        step -= viewPage * pp;
    }
    const float x0 = (float) (nameW + knobW + 14);
    return { x0 + (float) step * stepW + (float) (step / 4) * groupGap, (float) (headH + ch * rowH) + 3.0f, (float) stepW - 3.0f, (float) rowH - 6.0f };
}

void ChannelRack::paint (Graphics& g)
{
    using namespace theme;
    coat (g, getLocalBounds(), getTopLevelComponent()->getLocalBounds(), 37);
    auto* c = s.stepClip();
    print (g, s.beatTrack() != nullptr ? s.beatTrack()->getName().toUpperCase() : String ("CHANNEL RACK"), getLocalBounds().removeFromTop (headH).toFloat().reduced (14, 0).withWidth ((float) nameW), Justification::centredLeft, 14.0f);
    if (c == nullptr)
    {
        print (g, "No BEAT track in this song yet.\nClick + BEAT below (or drop a drum loop here) - D4WN makes one with a kit of 8 sounds.",
               getLocalBounds().reduced (40).withTrimmedTop (headH + 40).toFloat(), Justification::centredTop, 16.0f, TEXT.withAlpha (0.6f), 3);
        return;
    }

    auto p = c->getPattern (0);
    const int nSteps = p.getNumNotes();
    auto& chans = c->getChannels();
    const auto allLocks = s.locks();

    /* the step under the playhead */
    int now = -1;
    if (s.edit->getTransport().isPlaying())
    {
        const double rel = s.beatsNow() - c->getStartBeat().inBeats(), nl = p.getNoteLength().inBeats();
        if (rel >= 0 && rel < c->getLengthInBeats().inBeats()) now = (int) std::floor (rel / nl) % jmax (1, nSteps);
    }

    for (int ch = 0; ch < chans.size(); ++ch)
    {
        /* the name plate: a cap that lights when its channel plays */
        bool hit = now >= 0 && p.getNote (ch, now);
        auto nr = nameRect (ch);
        cap (g, nr, hit ? 0.55f : 0.0f, (uint32) (300 + ch));
        print (g, chans[ch]->name.get().isNotEmpty() ? chans[ch]->name.get() : drumName (ch), nr.reduced (10, 0),
               Justification::centredLeft, 12.5f, hit ? theme::dark (0xff0b1215) : TEXT);

        for (int st = 0; st < nSteps; ++st)
        {
            auto r = padRect (ch, st, nSteps);
            if (r.isEmpty()) continue;
            const bool on = p.getNote (ch, st);
            /* every other group of four a shade lighter, as on the classic step sequencers */
            if ((st / 4) % 2 == 1 && ! on) { g.setColour (Colour (0x0effffff)); g.fillRoundedRectangle (r.expanded (1.5f), 4); }
            const float vel = (float) p.getVelocity (ch, st) / 127.0f;
            if (lane == 0)
            {
                cap (g, r, on ? (st == now ? 1.0f : 0.35f + 0.55f * (vel < 0 ? 1.0f : vel)) : 0.0f, (uint32) (ch * 64 + st + 7));
                if (on)
                {
                    /* what was changed on this step, readable at a glance: length as a bar, chance as a number */
                    const double gate = p.getGate (ch, st);
                    if (std::abs (gate - 1.0) > 0.01)
                    {
                        g.setColour (Colour (0xcc050607));
                        g.fillRect (r.getX() + 3, r.getBottom() - 4, (float) jlimit (0.1, 1.0, gate / 2.0) * (r.getWidth() - 6), 2.0f);
                    }
                    const float chance = p.getProbability (ch, st);
                    if (chance < 0.995f)
                    {
                        g.setColour (theme::dark (0xff050607));
                        g.setFont (mono (9.0f));
                        g.drawText (String ((int) std::round (chance * 100)), r.reduced (2, 1), Justification::topLeft);
                    }
                }
                if (on)
                {
                    /* one dot per sound lock, in its knob's colour */
                    int dots = 0;
                    if (auto* inst = s.beatInstrument())
                        for (auto& l : allLocks)
                            if (l.ch == ch && l.st == st && dots < 3)
                            {
                                int pi = 0;
                                for (auto* ap : inst->getAutomatableParameters()) { if (ap->paramID == l.param) break; ++pi; }
                                g.setColour (lockColour (pi));
                                g.fillEllipse (r.getRight() - 6.0f - (float) dots * 5.0f, r.getY() + 3.0f, 4.0f, 4.0f);
                                ++dots;
                            }
                }
                if (panelOpen && ch == selCh && st == selSt)
                {
                    g.setColour (Colours::white.withAlpha (0.9f));
                    g.drawRoundedRectangle (r.expanded (1.5f), 4.0f, 1.5f);
                }
            }
            else
            {
                /* the lane: a bar per step, the value as its height */
                g.setColour (theme::dark (0xff08090b));
                g.fillPath (chamfer (r, 5));
                g.setColour (LINE_HI);
                g.strokePath (chamfer (r.reduced (0.5f), 5), PathStrokeType (1.0f));
                if (on)
                {
                    const float v = laneValue (ch, st);
                    g.setColour (GLOW.withAlpha (st == now ? 1.0f : 0.8f));
                    if (lane >= 4)
                    {
                        /* pan and pitch go both ways from the middle (the lane's own setting) */
                        auto in = r.reduced (3);
                        const float mid = in.getCentreY(), y = in.getBottom() - v * in.getHeight();
                        g.fillRect (in.getX(), jmin (mid, y), in.getWidth(), jmax (1.5f, std::abs (y - mid)));
                        g.setColour (LINE_HI); g.drawHorizontalLine ((int) mid, in.getX(), in.getRight());
                        if (lane == 5 && std::abs (v - 0.5f) > 0.01f)
                        {
                            g.setColour (TEXT); g.setFont (mono (9.0f));
                            const int semis = roundToInt ((v - 0.5f) * 24.0f);
                            g.drawText ((semis > 0 ? "+" : "") + String (semis), r.reduced (2, 1), Justification::topLeft);
                        }
                    }
                    else
                    {
                        auto bar = r.reduced (3).withTop (r.getBottom() - 3 - v * (r.getHeight() - 6));
                        g.fillRect (bar);
                    }
                }
            }
            if (st == now && ! on) { g.setColour (GLOW.withAlpha (0.22f)); g.fillRoundedRectangle (r.reduced (2), 3); }
        }
    }
    paintPanel (g);
}

void ChannelRack::paintPanel (Graphics& g)
{
    using namespace theme;
    auto a = panelArea();
    if (a.isEmpty()) return;
    g.setColour (theme::dark (0xff0d0f12));
    g.fillRect (a);
    g.setColour (LINE);
    g.drawVerticalLine (a.getX(), 0, (float) getHeight());
    if (tab > 0) return;   /* the lane pages paint themselves */
    auto r = a.reduced (18, 0).toFloat().withTrimmedTop ((float) tabsH);
    print (g, "STEP", r.withTop (r.getY() + 14).withHeight (18), Justification::centredLeft, 11.0f, DIM);
    auto* c = s.stepClip();
    const String chName = c != nullptr && c->getChannels()[selCh] != nullptr ? c->getChannels()[selCh]->name.get() : String();
    print (g, String (selSt + 1) + "  " + chName.toUpperCase(), r.withTop (r.getY() + 32).withHeight (28), Justification::centredLeft, 20.0f);
    print (g, "right-click a step to pick it", r.withTop (r.getY() + 62).withHeight (16), Justification::centredLeft, 11.0f, DIM);
    const char* names[] = { "VELOCITY", "CHANCE", "LENGTH" };
    for (int i = 0; i < 3; ++i)
    {
        auto k = (i == 0 ? stepVel : i == 1 ? stepChance : stepLen).getBounds().toFloat();
        print (g, names[i], k.withY (k.getY() - 16).withHeight (14), Justification::centred, 10.5f, DIM);
    }
    auto locks = r.withTop ((float) lockSectionY() - 10);
    g.setColour (LINE);
    g.drawHorizontalLine ((int) locks.getY(), locks.getX(), locks.getRight());
    auto* inst = s.beatInstrument();
    kitBtn.text = (s.linked() ? String ("LINK: ") : String ("KIT: ")) + (inst != nullptr ? inst->getName().toUpperCase() : String ("NONE"));
    print (g, "SOUND LOCKS", Rectangle<float> (locks.getX(), (float) lockSectionY() + 32, 140, 16), Justification::centredLeft, 10.5f, DIM);
    const int nParams = inst != nullptr ? inst->getNumAutomatableParameters() : 0;
    if (nParams == 0)
        print (g, "Pick one of the SWTD drum machines as KIT: then every knob of it can be locked to a step, and the locks show as coloured dots.",
               locks.withTop ((float) lockSectionY() + 56).withHeight (80), Justification::topLeft, 12.0f, TEXT.withAlpha (0.6f), 4);
    else
    {
        print (g, "PAGE " + String (lockPage + 1) + "/" + String (jmax (1, (lockList().size() + 8) / 9)), Rectangle<float> (locks.getRight() - 90, (float) lockSectionY() + 32, 90, 16), Justification::centredRight, 10.0f, DIM);
        for (int i = 0; i < 9; ++i)
        {
            auto* k = lockKnobs[i];
            auto* ap = lockParam (i);
            if (ap == nullptr || ! k->isVisible()) continue;
            const bool locked = s.lockAt (selCh, selSt, ap->paramID).has_value();
            k->light = locked ? lockColour (inst->getAutomatableParameters().indexOf (ap)) : DIM;
            auto kb = k->getBounds().toFloat();
            print (g, ap->getParameterShortName (12).toUpperCase(), kb.withY (kb.getBottom()).withHeight (13), Justification::centred, 9.5f, locked ? TEXT : DIM);
        }
    }
}

Array<te::AutomatableParameter*> ChannelRack::lockList() const
{
    Array<te::AutomatableParameter*> out;
    auto* inst = s.beatInstrument();
    if (inst == nullptr) return out;
    const String q = lockSearch.getText().trim();
    /* SWTD Link: only the knobs of the voice on the selected lane (search still finds all) */
    const StringArray* voice = nullptr;
    if (q.isEmpty() && s.linked() && isPositiveAndBelow (selCh, (int) s.linkVoices().size()))
        voice = &s.linkVoices()[(size_t) selCh].params;
    for (auto* ap : inst->getAutomatableParameters())
        if (voice != nullptr ? voice->contains (ap->getParameterName())
                             : (q.isEmpty() || ap->getParameterName().containsIgnoreCase (q))) out.add (ap);
    /* knobs that are already locked somewhere come first */
    auto all = s.locks();
    std::stable_sort (out.begin(), out.end(), [&all] (auto* a, auto* b) {
        auto has = [&all] (auto* p) { return std::any_of (all.begin(), all.end(), [p] (auto& l) { return l.param == p->paramID; }); };
        return has (a) && ! has (b); });
    return out;
}

te::AutomatableParameter* ChannelRack::lockParam (int i) const
{
    auto list = lockList();
    const int idx = lockPage * 9 + i;
    return idx < list.size() ? list[idx] : nullptr;
}

void ChannelRack::timerCallback()
{
    if (! isShowing()) return;
    auto* c = s.stepClip();
    if (c == nullptr) return;
    const int n = c->getPattern (0).getNumNotes();
    const double nl = c->getPattern (0).getNoteLength().inBeats();
    const int now = s.edit->getTransport().isPlaying() ? (int) std::floor ((s.beatsNow() - c->getStartBeat().inBeats()) / nl) % jmax (1, n) : -1;
    if (now != lastStep)
    {
        lastStep = now;
        trig.playing = now;
        trig.repaint();
        for (int i = 0; i < 8; ++i) { pageBtn[i].text = String (i + 1) + (n > perPage() && now >= 0 && now / perPage() == i ? String (" *") : String()); pageBtn[i].repaint(); }
        repaint();
    }
}

void ChannelRack::mouseDown (const MouseEvent& e)
{
    auto* c = s.stepClip();
    if (c == nullptr) return;
    auto p = c->getPattern (0);
    paintValue = -1;
    for (int ch = 0; ch < c->getChannels().size(); ++ch)
    {
        if (nameRect (ch).contains (e.position))
        {
            selectLane (ch);
            if (e.mods.isPopupMenu()) channelMenu (ch);
            else preview (ch);
            return;
        }
        for (int st = 0; st < p.getNumNotes(); ++st)
            if (padRect (ch, st, p.getNumNotes()).contains (e.position))
            {
                if (lane > 0)
                {
                    if (! p.getNote (ch, st)) { p.setNote (ch, st, true); }
                    setLaneValue (ch, st, jlimit (0.0f, 1.0f, (padRect (ch, st, p.getNumNotes()).getBottom() - e.position.y) / padRect (ch, st, p.getNumNotes()).getHeight()));
                    paintValue = 2;
                    repaint();
                    return;
                }
                if (e.mods.isPopupMenu())
                {
                    /* right-click: pick the step for the step panel */
                    selCh = ch; selSt = st; s.beatLane = ch;
                    if (! panelOpen) { panelOpen = true; resized(); }
                    repaint();
                    return;
                }
                selCh = ch; selSt = st;
                s.beatLane = ch;
                if (tab > 0) lanePanel->update();
                /* left toggles; a drag paints the same value (FL Studio style) */
                paintValue = e.mods.isPopupMenu() ? 0 : (p.getNote (ch, st) ? 0 : 1);
                p.setNote (ch, st, paintValue == 1);
                if (paintValue == 1) preview (ch);
                repaint();
                return;
            }
    }
}

void ChannelRack::mouseDrag (const MouseEvent& e)
{
    auto* c = s.stepClip();
    if (c == nullptr || paintValue < 0) return;
    auto p = c->getPattern (0);
    if (paintValue == 2)
    {
        for (int ch = 0; ch < c->getChannels().size(); ++ch)
            for (int st = 0; st < p.getNumNotes(); ++st)
            {
                auto r = padRect (ch, st, p.getNumNotes());
                if (e.position.x >= r.getX() && e.position.x < r.getRight() && ch == (int) ((e.mouseDownPosition.y - headH) / rowH) && p.getNote (ch, st))
                    setLaneValue (ch, st, jlimit (0.0f, 1.0f, (r.getBottom() - e.position.y) / r.getHeight()));
            }
        repaint();
        return;
    }
    for (int ch = 0; ch < c->getChannels().size(); ++ch)
        for (int st = 0; st < p.getNumNotes(); ++st)
            if (padRect (ch, st, p.getNumNotes()).contains (e.position) && p.getNote (ch, st) != (paintValue == 1))
            {
                p.setNote (ch, st, paintValue == 1);
                repaint();
            }
}

float ChannelRack::laneValue (int ch, int st, int which) const
{
    auto* c = s.stepClip();
    if (c == nullptr) return 0;
    auto p = c->getPattern (0);
    switch (which)
    {
        case 1:  return jmax (0, p.getVelocity (ch, st)) / 127.0f;
        case 2:  return p.getProbability (ch, st);
        case 4:  return s.stepExtra (ch, st, false);
        case 5:  return s.stepExtra (ch, st, true);
        default: return (float) jlimit (0.0, 1.0, p.getGate (ch, st) / 2.0);
    }
}

void ChannelRack::setLaneValue (int ch, int st, int which, float v)
{
    auto* c = s.stepClip();
    if (c == nullptr) return;
    auto p = c->getPattern (0);
    switch (which)
    {
        case 1:  p.setVelocity (ch, st, jlimit (1, 127, (int) std::round (v * 127))); break;
        case 2:  p.setProbability (ch, st, jlimit (0.05f, 1.0f, v)); break;
        case 4:  s.setStepExtra (ch, st, false, v); break;
        case 5:  s.setStepExtra (ch, st, true, std::round (v * 24.0f) / 24.0f); break;   /* whole semitones */
        default: p.setGate (ch, st, jlimit (0.05, 2.0, (double) v * 2.0)); break;
    }
}

void ChannelRack::preview (int ch) { s.previewLane (ch); }

void ChannelRack::channelMenu (int ch)
{
    PopupMenu m;
    m.addItem ("Load sample...", [this, ch] { chooseSample (ch); });
    m.addItem ("Slice a loop...", [this] {
        auto fc = std::make_shared<FileChooser> ("Slice a loop", File(), "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3");
        fc->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this, fc] (const FileChooser& f) {
            if (f.getResult().existsAsFile()) SliceDialog::open (s, f.getResult()); });
    });
    m.addSeparator();
    PopupMenu fill;
    for (int n : { 2, 4, 8, 16 })
        fill.addItem ("Every " + String (n) + " steps", [this, ch, n] {
            if (auto* c = s.stepClip()) { auto p = c->getPattern (0); for (int st = 0; st < p.getNumNotes(); ++st) p.setNote (ch, st, st % n == 0); repaint(); } });
    m.addSubMenu ("Fill", fill);
    m.addItem ("Clear steps", [this, ch] { if (auto* c = s.stepClip()) { c->getPattern (0).clearChannel (ch); repaint(); } });
    m.addItem ("Randomise", [this, ch] { if (auto* c = s.stepClip()) { c->getPattern (0).randomiseChannel (ch); repaint(); } });
    m.addItem ("Shift right", [this, ch] { if (auto* c = s.stepClip()) { c->getPattern (0).shiftChannel (ch, true); repaint(); } });
    m.addItem ("Shift left", [this, ch] { if (auto* c = s.stepClip()) { c->getPattern (0).shiftChannel (ch, false); repaint(); } });
    m.addSeparator();
    m.addItem ("Rename...", [this, ch] {
        auto* c = s.stepClip();
        if (c == nullptr || c->getChannels()[ch] == nullptr) return;
        auto* w = new AlertWindow ("Rename lane", {}, MessageBoxIconType::NoIcon);
        w->addTextEditor ("name", c->getChannels()[ch]->name.get());
        w->addButton ("OK", 1, KeyPress (KeyPress::returnKey));
        w->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));
        w->enterModalState (true, ModalCallbackFunction::create ([this, ch, w] (int r) {
            if (r == 1) if (auto* cl = s.stepClip()) if (auto* chan = cl->getChannels()[ch]) { chan->name = w->getTextEditorContents ("name").trim(); s.changed(); }
        }), true);
    });
    m.addItem ("Duplicate", s.kit() != nullptr, false, [this, ch] { s.duplicateLane (ch); });
    m.addItem ("Own track (own mixer channel)", s.kit() != nullptr, false, [this, ch] { s.laneToOwnTrack (ch); });
    m.addItem ("Remove channel", [this, ch] { if (auto* c = s.stepClip()) if (c->getChannels().size() > 1) { c->removeChannel (ch); s.changed(); } });
    m.showMenuAsync ({});
}

void ChannelRack::selectLane (int ch)
{
    selCh = ch;
    s.beatLane = ch;
    if (tab > 0) lanePanel->update();
    repaint();
}

void ChannelRack::chooseSample (int ch)
{
    auto fc = std::make_shared<FileChooser> ("Load a sample", File(), "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3");
    fc->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this, ch, fc] (const FileChooser& f) {
        if (f.getResult().existsAsFile()) loadSampleTo (ch, f.getResult()); });
}

void ChannelRack::loadSampleTo (int ch, const File& file)
{
    auto* c = s.stepClip();
    auto* k = s.ensureKit();
    if (c == nullptr || k == nullptr) { s.say ("Samples go into the built-in D4WN KIT: switch KIT to \"D4WN kit\" first"); return; }
    auto* chan = c->getChannels()[ch];
    if (chan == nullptr) return;
    const int note = chan->noteNumber.get();
    k->removePad (note);                      /* a fresh sound: no knobs of the old one */
    k->setPadFile (note, file);
    chan->name = file.getFileNameWithoutExtension();
    selectLane (ch);
    s.changed();
}

bool ChannelRack::isInterestedInFileDrag (const StringArray& files)
{
    for (auto& f : files) if (File (f).hasFileExtension ("wav;aif;aiff;flac;ogg;mp3")) return true;
    return false;
}

void ChannelRack::filesDropped (const StringArray& files, int x, int y)
{
    const File f (files[0]);
    auto smp = KitPlugin::load (f);
    if (smp == nullptr) return;
    const double secs = smp->buf.getNumSamples() / smp->rate;
    if (s.beatTrack() == nullptr) s.addBeatTrack();
    auto* c = s.stepClip();
    if (c == nullptr) return;
    int ch = -1;
    for (int i = 0; i < c->getChannels().size(); ++i) if (y >= headH + i * rowH && y < headH + (i + 1) * rowH && x < getWidth() - (panelOpen ? panelW : 0)) ch = i;
    /* a long sound is a loop: cut it; a short one is a hit for the lane under the mouse (or a new lane) */
    if (secs > 1.2) { SliceDialog::open (s, f); return; }
    if (ch < 0)
    {
        if (c->getChannels().size() >= 16) return;
        ch = c->getChannels().size();
        c->insertNewChannel (ch);
        if (auto* chan = c->getChannels()[ch]) chan->noteNumber = s.freeLaneNote();
    }
    loadSampleTo (ch, f);
}

/* ============================================================================== BeatView === */
void DockedPlugin::show (te::Plugin* p)
{
    if (p == plugin.get() && editor != nullptr) return;
    clear();
    plugin = p;
    auto* ext = dynamic_cast<te::ExternalPlugin*> (p);
    auto* inst = ext != nullptr ? ext->getAudioPluginInstance() : nullptr;
    if (inst == nullptr || ! inst->hasEditor()) return;
    if (p->windowState != nullptr) p->windowState->closeWindowExplicitly();   /* one editor at a time */
    editor.reset (inst->createEditorIfNeeded());
    if (editor != nullptr) { addAndMakeVisible (*editor); resized(); }
}

void DockedPlugin::clear()
{
    if (editor != nullptr && plugin != nullptr)
        if (auto* ext = dynamic_cast<te::ExternalPlugin*> (plugin.get()))
            if (auto* inst = ext->getAudioPluginInstance()) inst->editorBeingDeleted (editor.get());
    editor.reset();
    plugin = nullptr;
}

void DockedPlugin::resized()
{
    if (editor == nullptr) return;
    auto area = getLocalBounds().reduced (8);
    /* fill the space if the editor can be resized, keep its own size and centre it if not */
    if (editor->isResizable())
    {
        const double ratio = (double) editor->getWidth() / jmax (1, editor->getHeight());
        int w = area.getWidth(), h = (int) (w / ratio);
        if (h > area.getHeight()) { h = area.getHeight(); w = (int) (h * ratio); }
        editor->setSize (w, h);
    }
    else
    {
        /* a fixed-size editor bigger than the zone: smaller (as on a laptop), never cut off */
        editor->setScaleFactor (1.0f);
        const float sc = jmin (1.0f, (float) area.getWidth() / (float) jmax (1, editor->getWidth()), (float) area.getHeight() / (float) jmax (1, editor->getHeight()));
        if (sc < 0.999f) editor->setScaleFactor (jmax (0.4f, sc));
    }
    editor->setCentrePosition (area.getCentre());
    checkFit();
}

/* a plugin that cannot get smaller would hang over the arrangement (on Windows it is a window of its own and is not
   cut off): then it is hidden, and the zone says why and offers its own window */
void DockedPlugin::checkFit()
{
    if (editor == nullptr) { popBtn.setVisible (false); tooBig = false; return; }
    const auto room = getScreenBounds().expanded (2);
    const auto need = editor->getScreenBounds();
    const bool fits = room.contains (need) || ! isShowing();
    if (fits != editor->isVisible()) { editor->setVisible (fits); repaint(); }
    popBtn.setVisible (! fits);
    popBtn.setBounds (getLocalBounds().withSizeKeepingCentre (160, 34).translated (0, 46));
    tooBig = ! fits;
}

void DockedPlugin::paint (Graphics& g)
{
    g.fillAll (theme::BG);
    if (editor == nullptr) theme::print (g, "This instrument has no editor", getLocalBounds().toFloat(), Justification::centred, 15.0f, theme::DIM);
    else if (tooBig)
        theme::print (g, (plugin != nullptr ? plugin->getName().toUpperCase() : String()) + " needs more room (" + String (editor->getWidth()) + " x " + String (editor->getHeight())
                         + ").\nMake D4WN bigger, hide the INSPECTOR (F7) or DEVICES (F8) - or give it its own window:",
                      getLocalBounds().toFloat().reduced (20).withTrimmedBottom (40), Justification::centred, 14.0f, theme::TEXT.withAlpha (0.7f), 3);
}

BeatView::BeatView (Session& se, Host& h) : s (se), rack (se), playlist (se, h)
{
    playlist.compact = true;
    rack.onTogglePlaylist = [this] { showPlaylist = ! showPlaylist; playlist.setVisible (showPlaylist); bar.setVisible (showPlaylist); resized(); };
    rack.playlistShown = [this] { return showPlaylist; };
    addAndMakeVisible (rack);
    addAndMakeVisible (playlist);
    addAndMakeVisible (bar);
    addChildComponent (docked);
    for (auto* b : { &rackTab, &pluginTab }) { addChildComponent (b); b->textHeight = 11.5f; }
    rackTab.isOn = [this] { return ! pluginMode; };
    pluginTab.isOn = [this] { return pluginMode; };
    rackTab.onClick = [this] { setPluginMode (false); };
    pluginTab.onClick = [this] { setPluginMode (true); };
    addChildComponent (playsBtn);
    playsBtn.textHeight = 11.0f;
    playsBtn.isOn = [this] { return s.rackPlays(); };
    playsBtn.onClick = [this] {
        const bool rack = ! s.rackPlays();
        s.setRackPlays (rack);
        docked.clear();                 /* the machine's panel opens again, now in the right view */
        if (! embedded) setPluginMode (! rack);
    };
    playsBtn.setTooltip ("Who plays the beat: the drum machine's own sequencer (its SEQ view) or D4WN's step rack");
    rackTab.setTooltip ("D4WN's step sequencer");
    pluginTab.setTooltip ("The drum machine's own panel, right here instead of a floating window");
    layout.setItemLayout (0, 160, -1.0, -0.6);
    layout.setItemLayout (1, 6, 6, 6);
    layout.setItemLayout (2, 100, -1.0, -0.4);
    s.addChangeListener (this);
}

BeatView::~BeatView() { s.removeChangeListener (this); docked.clear(); }

bool BeatView::hasDockable() const { return dynamic_cast<te::ExternalPlugin*> (s.beatInstrument()) != nullptr; }

void BeatView::setPluginMode (bool on)
{
    /* in the DRUMS tab the drum machine's panel opens in the lower zone's PLUGIN tab, like every plugin */
    if (on && embedded) { if (auto* p = s.beatInstrument()) openPluginWindow (*p); on = false; }
    pluginMode = on && hasDockable();
    if (pluginMode) docked.show (s.beatInstrument()); else docked.clear();
    docked.setVisible (pluginMode);
    rack.setVisible (! pluginMode);
    rackTab.repaint(); pluginTab.repaint();
    resized();
}

void BeatView::changeListenerCallback (ChangeBroadcaster*)
{
    const bool dockable = hasDockable();
    const bool wasVisible = pluginTab.isVisible();
    if (embedded)
    {
        /* one tab bar only: no RACK / PLUGIN tabs of its own; who plays the beat stays a button */
        rackTab.setVisible (false);
        pluginTab.setVisible (false);
        auto* inst = s.beatInstrument();
        playsBtn.setVisible (dockable && s.linked());
        if (dockable) playsBtn.text = s.rackPlays() ? String ("PLAYS: D4WN RACK") : "PLAYS: " + inst->getName().toUpperCase();
        resized();
        return;
    }
    rackTab.setVisible (dockable);
    pluginTab.setVisible (dockable);
    if (dockable)
    {
        auto* inst = s.beatInstrument();
        pluginTab.text = inst->getName().toUpperCase();
        playsBtn.setVisible (s.linked());
        playsBtn.text = s.rackPlays() ? String ("PLAYS: D4WN RACK") : "PLAYS: " + inst->getName().toUpperCase();
        /* our own drum machines open in their own panel by default: the workflow the user already knows */
        if (! wasVisible && Session::isSwtdPlugin (*inst)) setPluginMode (true);
        else if (pluginMode && docked.shown() != inst) setPluginMode (true);
    }
    else if (pluginMode) setPluginMode (false);
    if (! dockable) playsBtn.setVisible (false);
    resized();
}

void BeatView::paint (Graphics& g) { g.fillAll (theme::BG); }

void BeatView::resized()
{
    auto r = getLocalBounds();
    if (embedded && playsBtn.isVisible()) playsBtn.setBounds (r.removeFromTop (30).reduced (10, 3).removeFromRight (230));
    if (rackTab.isVisible())
    {
        auto tabs = r.removeFromTop (34).reduced (10, 4);
        rackTab.setBounds (tabs.removeFromLeft (110));
        tabs.removeFromLeft (2);
        pluginTab.setBounds (tabs.removeFromLeft (150));
        playsBtn.setBounds (tabs.removeFromRight (230));
    }
    Component* top = pluginMode ? (Component*) &docked : (Component*) &rack;
    if (! showPlaylist) { top->setBounds (r); return; }
    Component* comps[] = { top, &bar, &playlist };
    layout.layOutComponents (comps, 3, r.getX(), r.getY(), r.getWidth(), r.getHeight(), true, true);
}
