/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
/* LIVE: the clip launcher (Ableton's session view). Tracks are columns, scenes are rows. A click launches a clip
 * on the next bar, a scene launches its whole row, stop cells stop a track, BACK TO ARRANGEMENT hands the tracks
 * back to the timeline. Double-click an empty slot: a new clip (a pattern on the BEAT track). */
#include "Views.h"

using namespace theme;

LiveView::LiveView (Session& se) : s (se)
{
    addAndMakeVisible (editor);
    for (auto* b : { &stopAll, &backToArr }) { addAndMakeVisible (b); b->textHeight = 11.5f; }
    stopAll.onClick = [this] { for (auto* t : s.tracks()) stopTrack (*t); };
    backToArr.onClick = [this] {
        for (auto* t : s.tracks()) { stopTrack (*t); t->playSlotClips = false; }
        repaint();
    };
    backToArr.setTooltip ("Every track plays its arrangement again");
    s.addChangeListener (this);
    startTimerHz (20);
}

LiveView::~LiveView() { s.removeChangeListener (this); }

void LiveView::resized()
{
    const int gridBottom = (int) stopCell (0).getBottom() + 14;
    editor.setBounds (getLocalBounds().withTop (jmin (gridBottom, getHeight() - 160)));
    auto r = getLocalBounds().reduced (12, 10).removeFromTop (34);
    backToArr.setBounds (r.removeFromRight (220));
    r.removeFromRight (6);
    stopAll.setBounds (r.removeFromRight (110));
}

Rectangle<float> LiveView::cell (int track, int scene) const
{
    const float x0 = 12.0f, y0 = 10.0f + 34 + 10 + headH;
    return { x0 + (float) track * colW, y0 + (float) scene * rowH, (float) colW - 6, (float) rowH - 6 };
}

Rectangle<float> LiveView::stopCell (int track) const { return cell (track, numScenes).withHeight (24); }
Rectangle<float> LiveView::sceneBtn (int scene) const
{
    auto c = cell (s.tracks().size(), scene);
    return c.withWidth (90.0f).translated (8, 0);
}

te::ClipSlot* LiveView::slot (te::AudioTrack& t, int scene) const
{
    auto& list = t.getClipSlotList();
    list.ensureNumberOfSlots (numScenes);
    return list.getClipSlots()[scene];
}

std::optional<te::MonotonicBeat> LiveView::nextBar()
{
    auto& tr = s.edit->getTransport();
    if (! tr.isPlaying()) { tr.play (false); return std::nullopt; }
    if (auto* ctx = tr.getCurrentPlaybackContext())
        if (auto sp = ctx->getSyncPoint())
        {
            const auto next = s.edit->getLaunchQuantisation().getNext (sp->beat);
            return te::MonotonicBeat { sp->monotonicBeat.v + (next - sp->beat) };
        }
    return std::nullopt;
}

void LiveView::launch (te::AudioTrack& t, int scene)
{
    auto* sl = slot (t, scene);
    auto* c = sl != nullptr ? sl->getClip() : nullptr;
    if (c == nullptr) { stopTrack (t); return; }
    if (auto lh = c->getLaunchHandle())
    {
        const auto at = nextBar();
        /* only one clip per track plays: the others stop where this one starts */
        for (auto* other : t.getClipSlotList().getClipSlots())
            if (auto* oc = other->getClip(); oc != nullptr && oc != c)
                if (auto olh = oc->getLaunchHandle()) olh->stop (at);
        t.playSlotClips = true;
        lh->play (at);
    }
    if (auto* mc = dynamic_cast<te::MidiClip*> (c)) s.selectClip (mc);
}

void LiveView::stopTrack (te::AudioTrack& t)
{
    const auto at = s.edit->getTransport().isPlaying() ? nextBar() : std::nullopt;
    for (auto* sl : t.getClipSlotList().getClipSlots())
        if (auto* c = sl->getClip())
            if (auto lh = c->getLaunchHandle()) lh->stop (at);
}

void LiveView::paint (Graphics& g)
{
    auto window = getTopLevelComponent()->getLocalBounds();
    coat (g, getLocalBounds(), window, 97, BG.brighter (0.02f));
    auto head = getLocalBounds().reduced (12, 10).removeFromTop (34).toFloat();
    g.setColour (TEXT);
    auto f = mono (24.0f); f.setExtraKerningFactor (0.08f);
    g.setFont (f);
    g.drawText ("LIVE", head.removeFromLeft (90), Justification::centredLeft);
    print (g, "click: launch on the next bar  |  double-click an empty slot: new clip  |  scenes launch a whole row",
           head.withTrimmedRight (350), Justification::centredLeft, 12.0f, DIM);

    auto ts = s.tracks();
    const uint32 now = Time::getMillisecondCounter();
    for (int ti = 0; ti < ts.size(); ++ti)
    {
        auto* t = ts[ti];
        const Colour col = s.colourOf (*t);
        auto h = cell (ti, 0).withY (cell (ti, 0).getY() - headH).withHeight ((float) headH - 6);
        g.setColour (col.withAlpha (t->playSlotClips.get() ? 1.0f : 0.55f));
        g.fillRect (h.withHeight (3.0f));
        print (g, t->getName(), h.withTrimmedTop (4), Justification::centredLeft, 12.5f, t->playSlotClips.get() ? TEXT : DIM);

        for (int sc = 0; sc < numScenes; ++sc)
        {
            auto r = cell (ti, sc);
            auto* sl = slot (*t, sc);
            auto* c = sl != nullptr ? sl->getClip() : nullptr;
            if (c == nullptr)
            {
                g.setColour (Colour (0xff0b0c0f));
                g.fillPath (chamfer (r, 5));
                g.setColour (LINE);
                g.strokePath (chamfer (r.reduced (0.5f), 5), PathStrokeType (1.0f));
                continue;
            }
            auto lh = c->getLaunchHandle();
            const bool playing = lh != nullptr && lh->getPlayingStatus() == te::LaunchHandle::PlayState::playing;
            const bool queued = lh != nullptr && lh->getQueuedStatus().has_value();
            g.setColour (col.withAlpha (playing ? 0.85f : 0.35f));
            g.fillPath (chamfer (r, 5));
            if (queued && (now / 250) % 2 == 0) { g.setColour (Colours::white); g.strokePath (chamfer (r.reduced (1), 5), PathStrokeType (2.0f)); }
            /* the play triangle, and while playing how far through the clip it is */
            Path p;
            auto tri = r.withWidth (r.getHeight()).reduced (r.getHeight() * 0.3f);
            if (playing) p.addRectangle (tri.reduced (2)); else p.addTriangle (tri.getX(), tri.getY(), tri.getX(), tri.getBottom(), tri.getRight(), tri.getCentreY());
            g.setColour (playing ? Colour (0xff050607) : TEXT);
            g.fillPath (p);
            print (g, c->getName(), r.withTrimmedLeft (r.getHeight()).reduced (2, 0), Justification::centredLeft, 11.5f, playing ? Colour (0xff050607) : TEXT);
            if (playing)
            {
                const double len = jmax (0.001, c->getLengthInBeats().inBeats());
                const double pos = std::fmod (s.beatsNow(), len);
                g.setColour (Colour (0xff050607));
                g.fillRect (r.getX() + 4, r.getBottom() - 4, (float) jlimit (0.0, 1.0, pos / len) * (r.getWidth() - 8), 2.0f);
            }
        }
        auto st = stopCell (ti);
        g.setColour (Colour (0xff0b0c0f));
        g.fillPath (chamfer (st, 4));
        g.setColour (DIM);
        g.fillRect (Rectangle<float> (8, 8).withCentre (st.getCentre()));
    }
    for (int sc = 0; sc < numScenes; ++sc)
    {
        auto b = sceneBtn (sc);
        cap (g, b, 0.0f, (uint32) (1100 + sc));
        Path p;
        auto tri = b.withWidth (b.getHeight()).reduced (b.getHeight() * 0.32f);
        p.addTriangle (tri.getX(), tri.getY(), tri.getX(), tri.getBottom(), tri.getRight(), tri.getCentreY());
        g.setColour (GLOW);
        g.fillPath (p);
        print (g, "SCENE " + String (sc + 1), b.withTrimmedLeft (b.getHeight()), Justification::centredLeft, 11.0f);
    }
    if (ts.isEmpty()) print (g, "Add a track first (TRACK > + TRACK)", getLocalBounds().toFloat(), Justification::centred, 16.0f, DIM);
}

void LiveView::timerCallback()
{
    if (isShowing()) repaint();
}

void LiveView::mouseDown (const MouseEvent& e)
{
    auto ts = s.tracks();
    for (int sc = 0; sc < numScenes; ++sc)
        if (sceneBtn (sc).contains (e.position)) { for (auto* t : ts) launch (*t, sc); return; }
    for (int ti = 0; ti < ts.size(); ++ti)
    {
        if (stopCell (ti).contains (e.position)) { stopTrack (*ts[ti]); return; }
        for (int sc = 0; sc < numScenes; ++sc)
            if (cell (ti, sc).contains (e.position))
            {
                auto* sl = slot (*ts[ti], sc);
                if (e.mods.isPopupMenu() && sl != nullptr && sl->getClip() != nullptr)
                {
                    PopupMenu m;
                    m.addItem ("Delete clip", [this, sl] { if (auto* c = sl->getClip()) c->removeFromParent(); s.changed(); });
                    m.showMenuAsync ({});
                    return;
                }
                if (sl != nullptr && sl->getClip() != nullptr) launch (*ts[ti], sc);
                s.selectTrack (ts[ti]);
                return;
            }
    }
}

void LiveView::mouseDoubleClick (const MouseEvent& e)
{
    auto ts = s.tracks();
    for (int ti = 0; ti < ts.size(); ++ti)
        for (int sc = 0; sc < numScenes; ++sc)
            if (cell (ti, sc).contains (e.position))
            {
                auto* sl = slot (*ts[ti], sc);
                if (sl == nullptr || sl->getClip() != nullptr) return;
                const bool beat = ts[ti] == s.beatTrack();
                auto* c = te::insertNewClip (*sl, beat ? te::TrackItem::Type::step : te::TrackItem::Type::midi,
                                             (beat ? "Pattern " : "Clip ") + String (sc + 1),
                                             te::EditTimeRange (te::BeatPosition(), te::BeatDuration::fromBeats (beat ? 4 : 16)));
                if (auto* stc = dynamic_cast<te::StepClip*> (c))
                {
                    stc->repeatSequence = true;
                    if (auto* main = s.stepClip())
                        for (auto* ch : stc->getChannels())
                            if (auto* src = main->getChannels()[ch->getIndex()]) { ch->noteNumber = src->noteNumber.get(); ch->name = src->name.get(); }
                }
                if (auto* mc = dynamic_cast<te::MidiClip*> (c)) s.selectClip (mc);
                s.changed();
                repaint();
                return;
            }
}
