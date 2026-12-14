/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
#include "Views.h"

/* =========================================================================== ChannelRack === */
ChannelRack::ChannelRack (Session& se) : s (se)
{
    for (auto* b : { &steps16, &steps32, &clear, &random, &addCh }) { addAndMakeVisible (b); b->textHeight = 11.0f; }
    auto numSteps = [this] { auto* c = s.stepClip(); return c != nullptr ? c->getPattern (0).getNumNotes() : 16; };
    steps16.isOn = [numSteps] { return numSteps() == 16; };
    steps32.isOn = [numSteps] { return numSteps() == 32; };
    auto setSteps = [this] (int n) {
        if (auto* c = s.stepClip()) { auto p = c->getPattern (0); p.setNumNotes (n); s.changed(); }
    };
    steps16.onClick = [setSteps] { setSteps (16); };
    steps32.onClick = [setSteps] { setSteps (32); };
    clear.onClick  = [this] { if (auto* c = s.stepClip()) { c->getPattern (0).clear(); repaint(); } };
    random.onClick = [this] { if (auto* c = s.stepClip()) { c->getPattern (0).randomiseSteps(); repaint(); } };
    addCh.onClick  = [this] {
        auto* c = s.stepClip();
        if (c == nullptr || c->getChannels().size() >= 16) return;
        const int i = c->getChannels().size();
        c->insertNewChannel (i);
        if (auto* ch = c->getChannels()[i])
        {
            ch->noteNumber = 60 + i;
            ch->name = "Channel " + String (i + 1);
        }
        s.changed();
    };
    for (int i = 0; i < 4; ++i)
    {
        addAndMakeVisible (laneBtn[i]);
        laneBtn[i].textHeight = 11.0f;
        laneBtn[i].isOn = [this, i] { return lane == i; };
        laneBtn[i].onClick = [this, i] { lane = i; for (auto& b : laneBtn) b.repaint(); repaint(); };
    }
    lane = jlimit (0, 3, SystemStats::getEnvironmentVariable ("D4WN_LANE", "0").getIntValue());   /* for screenshots */
    laneBtn[1].setTooltip ("Velocity per step: drag up and down on a step");
    laneBtn[2].setTooltip ("Chance per step: how often it plays (Elektron's trig probability)");
    laneBtn[3].setTooltip ("Length per step: short blips to long notes");
    steps16.setTooltip ("16 steps: one bar of 16ths");
    steps32.setTooltip ("32 steps: two bars");
    random.setTooltip ("Throw the dice on the whole pattern");
    addCh.setTooltip ("Add a channel; right-click its name to load a sample");
    s.addChangeListener (this);
    rebuild();
    startTimerHz (30);
}

ChannelRack::~ChannelRack() { s.removeChangeListener (this); }

void ChannelRack::changeListenerCallback (ChangeBroadcaster*)
{
    for (auto* b : { &steps16, &steps32, &addCh }) b->setVisible (s.pro());
    for (auto& b : laneBtn) b.setVisible (s.pro());
    if (! s.pro()) lane = 0;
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
    auto head = getLocalBounds().removeFromTop (headH).reduced (10, 8);
    head.removeFromLeft (nameW + knobW + 10);
    for (auto* b : { &steps16, &steps32 }) { b->setBounds (head.removeFromLeft (44)); head.removeFromLeft (4); }
    head.removeFromLeft (12);
    for (auto* b : { &clear, &random }) { b->setBounds (head.removeFromLeft (76)); head.removeFromLeft (4); }
    addCh.setBounds (head.removeFromRight (104));
    head.removeFromRight (16);
    for (int i = 3; i >= 0; --i) { laneBtn[i].setBounds (head.removeFromRight (i == 1 ? 84 : 72)); head.removeFromRight (2); }

    const int n = jmax (1, knobs.size());
    rowH = jlimit (30, 46, (getHeight() - headH - 8) / n);
    for (int i = 0; i < knobs.size(); ++i)
        knobs[i]->setBounds (nameW + 4, headH + i * rowH, knobW, rowH);
}

Rectangle<float> ChannelRack::nameRect (int ch) const
{
    return { 10.0f, (float) (headH + ch * rowH) + 3.0f, (float) nameW - 10.0f, (float) rowH - 6.0f };
}

Rectangle<float> ChannelRack::padRect (int ch, int step, int numSteps) const
{
    const float x0 = (float) (nameW + knobW + 14), w = (float) getWidth() - x0 - 12;
    const float gap = 8.0f, pw = (w - gap * (float) (numSteps / 4 - 1)) / (float) numSteps;
    return { x0 + (float) step * pw + (float) (step / 4) * gap, (float) (headH + ch * rowH) + 3.0f, pw - 3.0f, (float) rowH - 6.0f };
}

void ChannelRack::paint (Graphics& g)
{
    using namespace theme;
    coat (g, getLocalBounds(), getTopLevelComponent()->getLocalBounds(), 37);
    auto* c = s.stepClip();
    print (g, "CHANNEL RACK", getLocalBounds().removeFromTop (headH).toFloat().reduced (14, 0).withWidth ((float) nameW), Justification::centredLeft, 14.0f);
    if (c == nullptr) return;

    auto p = c->getPattern (0);
    const int nSteps = p.getNumNotes();
    auto& chans = c->getChannels();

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
               Justification::centredLeft, 12.5f, hit ? Colour (0xff0b1215) : TEXT);

        for (int st = 0; st < nSteps; ++st)
        {
            auto r = padRect (ch, st, nSteps);
            const bool on = p.getNote (ch, st);
            /* every other group of four a shade lighter, as on the classic step sequencers */
            if ((st / 4) % 2 == 1 && ! on) { g.setColour (Colour (0x0effffff)); g.fillRoundedRectangle (r.expanded (1.5f), 4); }
            const float vel = (float) p.getVelocity (ch, st) / 127.0f;
            if (lane == 0)
                cap (g, r, on ? (st == now ? 1.0f : 0.55f + 0.35f * (vel < 0 ? 1.0f : vel)) : 0.0f, (uint32) (ch * 64 + st + 7));
            else
            {
                /* the lane: a bar per step, the value as its height */
                g.setColour (Colour (0xff08090b));
                g.fillPath (chamfer (r, 5));
                g.setColour (LINE_HI);
                g.strokePath (chamfer (r.reduced (0.5f), 5), PathStrokeType (1.0f));
                if (on)
                {
                    const float v = laneValue (ch, st);
                    auto bar = r.reduced (3).withTop (r.getBottom() - 3 - v * (r.getHeight() - 6));
                    g.setColour (GLOW.withAlpha (st == now ? 1.0f : 0.8f));
                    g.fillRect (bar);
                }
            }
            if (st == now && ! on) { g.setColour (GLOW.withAlpha (0.22f)); g.fillRoundedRectangle (r.reduced (2), 3); }
        }
    }
}

void ChannelRack::timerCallback()
{
    auto* c = s.stepClip();
    if (c == nullptr) return;
    const int n = c->getPattern (0).getNumNotes();
    const double nl = c->getPattern (0).getNoteLength().inBeats();
    const int now = s.edit->getTransport().isPlaying() ? (int) std::floor ((s.beatsNow() - c->getStartBeat().inBeats()) / nl) % jmax (1, n) : -1;
    if (now != lastStep) { lastStep = now; repaint(); }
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
                /* right-click clears, left toggles; a drag paints the same value (FL Studio style) */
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

float ChannelRack::laneValue (int ch, int st) const
{
    auto* c = s.stepClip();
    if (c == nullptr) return 0;
    auto p = c->getPattern (0);
    switch (lane)
    {
        case 1:  return jmax (0, p.getVelocity (ch, st)) / 127.0f;
        case 2:  return p.getProbability (ch, st);
        default: return (float) jlimit (0.0, 1.0, p.getGate (ch, st) / 2.0);
    }
}

void ChannelRack::setLaneValue (int ch, int st, float v)
{
    auto* c = s.stepClip();
    if (c == nullptr) return;
    auto p = c->getPattern (0);
    switch (lane)
    {
        case 1:  p.setVelocity (ch, st, jlimit (1, 127, (int) std::round (v * 127))); break;
        case 2:  p.setProbability (ch, st, jlimit (0.05f, 1.0f, v)); break;
        default: p.setGate (ch, st, jlimit (0.05, 2.0, (double) v * 2.0)); break;
    }
}

void ChannelRack::preview (int ch)
{
    auto* c = s.stepClip();
    auto* t = s.beatTrack();
    if (c == nullptr || t == nullptr || s.edit->getTransport().isPlaying()) return;
    if (auto* chan = c->getChannels()[ch])
    {
        static const te::MPESourceID src = te::createUniqueMPESourceID();
        t->injectLiveMidiMessage (MidiMessage::noteOn (1, chan->noteNumber.get(), (uint8) jlimit (1, 127, chan->noteValue.get())), src);
        t->injectLiveMidiMessage (MidiMessage::noteOff (1, chan->noteNumber.get()), src);
    }
}

void ChannelRack::channelMenu (int ch)
{
    PopupMenu m;
    m.addItem ("Load sample...", [this, ch] {
        auto fc = std::make_shared<FileChooser> ("Load a sample", File(), "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3");
        fc->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this, ch, fc] (const FileChooser& f) {
            auto file = f.getResult();
            auto* c = s.stepClip();
            if (! file.existsAsFile() || c == nullptr) return;
            auto* bt = s.beatTrack();
            auto* sampler = bt != nullptr ? bt->pluginList.findFirstPluginOfType<te::SamplerPlugin>() : nullptr;
            auto* chan = c->getChannels()[ch];
            if (sampler == nullptr || chan == nullptr) return;
            if (ch < sampler->getNumSounds()) sampler->setSoundMedia (ch, file.getFullPathName());
            else
            {
                sampler->addSound (file.getFullPathName(), file.getFileNameWithoutExtension(), 0.0, 0.0, 1.0f);
                sampler->setSoundParams (sampler->getNumSounds() - 1, chan->noteNumber.get(), chan->noteNumber.get(), chan->noteNumber.get());
            }
            chan->name = file.getFileNameWithoutExtension();
            s.changed();
        });
    });
    m.addItem ("Clear steps", [this, ch] { if (auto* c = s.stepClip()) { c->getPattern (0).clearChannel (ch); repaint(); } });
    m.addItem ("Randomise", [this, ch] { if (auto* c = s.stepClip()) { c->getPattern (0).randomiseChannel (ch); repaint(); } });
    m.addItem ("Shift right", [this, ch] { if (auto* c = s.stepClip()) { c->getPattern (0).shiftChannel (ch, true); repaint(); } });
    m.addItem ("Shift left", [this, ch] { if (auto* c = s.stepClip()) { c->getPattern (0).shiftChannel (ch, false); repaint(); } });
    m.addSeparator();
    m.addItem ("Remove channel", [this, ch] { if (auto* c = s.stepClip()) if (c->getChannels().size() > 1) { c->removeChannel (ch); s.changed(); } });
    m.showMenuAsync ({});
}

/* ============================================================================== BeatView === */
BeatView::BeatView (Session& s, Host& h) : rack (s), playlist (s, h)
{
    playlist.compact = true;
    addAndMakeVisible (rack);
    addAndMakeVisible (playlist);
    addAndMakeVisible (bar);
    layout.setItemLayout (0, 160, -1.0, -0.6);
    layout.setItemLayout (1, 6, 6, 6);
    layout.setItemLayout (2, 100, -1.0, -0.4);
}

void BeatView::paint (Graphics& g) { g.fillAll (theme::BG); }

void BeatView::resized()
{
    Component* comps[] = { &rack, &bar, &playlist };
    layout.layOutComponents (comps, 3, 0, 0, getWidth(), getHeight(), true, true);
}
