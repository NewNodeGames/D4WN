/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
#include "Views.h"

/* one channel strip: name, inserts (SWTD plugins first in the + menu), pan, mute/solo, fader with meter, level */
class MixStrip : public Component
{
public:
    MixStrip (Session& se, Host& h, te::AudioTrack* track, int index)
        : s (se), host (h), t (track), idx (index),
          pan (34.0f, (uint32) (500 + index * 31)), fader ((uint32) (700 + index * 17)),
          mute ("M", (uint32) (40 + index)), solo ("S", (uint32) (80 + index))
    {
        for (Component* c : { (Component*) &pan, (Component*) &fader }) addAndMakeVisible (c);
        if (t != nullptr) { addAndMakeVisible (mute); addAndMakeVisible (solo); }
        fader.get = [this] { auto* v = vol(); return v != nullptr ? te::decibelsToVolumeFaderPosition (v->getVolumeDb()) : 0.0f; };
        fader.set = [this] (float x) { if (auto* v = vol()) v->setVolumeDb (te::volumeFaderPositionToDB (x)); };
        fader.resetTo = te::decibelsToVolumeFaderPosition (0.0f);
        fader.setTooltip ("Volume (double-click: 0 dB, shift: fine)");
        pan.get = [this] { auto* v = vol(); return v != nullptr ? (v->getPan() + 1.0f) * 0.5f : 0.5f; };
        pan.set = [this] (float x) { if (auto* v = vol()) v->setPan (x * 2.0f - 1.0f); };
        pan.resetTo = 0.5f;
        pan.setTooltip ("Pan (double-click: centre)");
        mute.isOn = [this] { return t->isMuted (false); };
        mute.onClick = [this] { t->setMute (! t->isMuted (false)); };
        solo.isOn = [this] { return t->isSolo (false); };
        solo.onClick = [this] { t->setSolo (! t->isSolo (false)); };
        attach();
    }

    ~MixStrip() override { detach(); }

    te::AudioTrack* track() const { return t; }

    void attach()
    {
        detach();
        if (t != nullptr) { if (auto* lm = t->getLevelMeterPlugin()) { measurer = &lm->measurer; } }
        else if (auto* ctx = s.edit->getCurrentPlaybackContext()) measurer = &ctx->masterLevels;
        if (measurer != nullptr) measurer->addClient (client);
    }
    void detach() { if (measurer != nullptr) measurer->removeClient (client); measurer = nullptr; }

    void tick()
    {
        if (measurer == nullptr && t == nullptr) attach();
        for (int c = 0; c < 2; ++c)
        {
            const float db = client.getAndClearAudioLevel (c).dB;
            level[c] = db > level[c] ? db : jmax (-100.0f, level[c] - 1.6f);
        }
        if (level[0] == shownLevel[0] && level[1] == shownLevel[1]) return;   /* idle: no repaint */
        shownLevel[0] = level[0]; shownLevel[1] = level[1];
        repaint (meterArea().toNearestInt().expanded (2));
        repaint (readout().toNearestInt().expanded (2));
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (6);
        r.removeFromTop (34);                                   /* name */
        r.removeFromTop (slotH * (maxSlots + 1) + 8);           /* inserts */
        pan.setBounds (r.removeFromTop (48).withSizeKeepingCentre (48, 48));
        auto ms = r.removeFromTop (30);
        if (t != nullptr)
        {
            mute.setBounds (ms.removeFromLeft (ms.getWidth() / 2).reduced (3, 2));
            solo.setBounds (ms.reduced (3, 2));
        }
        r.removeFromBottom (34);                                /* the readout */
        fader.setBounds (r.withTrimmedRight (26).withTrimmedTop (4));
    }

    void paint (Graphics& g) override
    {
        using namespace theme;
        coat (g, getLocalBounds(), getTopLevelComponent()->getLocalBounds(), (uint32) (60 + idx), t == nullptr ? Colour (0xff272a2f) : COAT);
        g.setColour (Colour (0x90000000));
        g.drawVerticalLine (getWidth() - 1, 0, (float) getHeight());

        /* the name, lit when it is the selected track */
        auto name = getLocalBounds().reduced (6).removeFromTop (28).toFloat();
        const bool sel = t != nullptr && t == s.selectedTrack();
        well (g, name, 3);
        if (sel) glowText (g, t->getName(), name.reduced (4, 0), Justification::centred, 13.0f);
        else print (g, t != nullptr ? t->getName() : String ("MASTER"), name.reduced (4, 0), Justification::centred, 13.0f);

        /* the inserts; on the master the mastering chain with STR34M1X built in */
        auto plugins = inserts();
        const bool hasMastering = t != nullptr || std::any_of (plugins.begin(), plugins.end(), [] (auto* p) { return Session::isMasteringPlugin (*p); });
        if (t == nullptr) print (g, "MASTERING", Rectangle<float> (6, 30, (float) getWidth() - 12, 12), Justification::centred, 10.0f, GLOW.withAlpha (0.8f));
        for (int i = 0; i <= maxSlots; ++i)
        {
            if (! s.pro() && t != nullptr && i > 0) break;   /* BEGINNER: the instrument only */
            if (! hasMastering && i == plugins.size())
            {
                auto r = slot (i);
                g.setColour (Colour (0xff111316));
                g.fillRoundedRectangle (r, 2.5f);
                print (g, "STR34M1X: get it in P0RT4L", r.reduced (5, 0), Justification::centredLeft, 10.0f, DIM);
                continue;
            }
            auto r = slot (i);
            g.setColour (Colour (0xff111316));
            g.fillRoundedRectangle (r, 2.5f);
            if (i < plugins.size())
            {
                auto* p = plugins[i];
                const bool inst = p->isSynth() || dynamic_cast<te::SamplerPlugin*> (p) != nullptr;
                g.setColour ((inst ? GLOW : TEXT).withAlpha (p->isEnabled() ? 0.9f : 0.35f));
                g.setFont (font (11.0f, false));
                g.drawFittedText (p->getName(), r.reduced (5, 0).toNearestInt(), Justification::centredLeft, 1, 0.8f);
            }
            else if (i == plugins.size())
            {
                g.setColour (DIM);
                g.setFont (font (11.0f));
                g.drawText ("+ FX", r, Justification::centred);
            }
        }

        /* the meter beside the fader: LED ladder in the glow colour, red at the top */
        auto m = meterArea();
        g.setColour (Colour (0xff07080a));
        g.fillRoundedRectangle (m, 2);
        const int seg = 30;
        for (int c = 0; c < 2; ++c)
        {
            auto col = m.reduced (2).withWidth ((m.getWidth() - 5) / 2).translated ((float) c * (m.getWidth() - 4) / 2, 0);
            const float norm = jlimit (0.0f, 1.0f, (level[c] + 60.0f) / 66.0f);
            for (int i = 0; i < seg; ++i)
            {
                const float h = col.getHeight() / (float) seg;
                auto r = Rectangle<float> (col.getX(), col.getBottom() - (float) (i + 1) * h, col.getWidth(), h - 1);
                const bool on = (float) i < norm * (float) seg;
                Colour cc = i >= seg - 3 ? REC : i >= seg - 7 ? Colour (0xffffc23a) : GLOW;
                g.setColour (on ? cc : cc.withAlpha (0.08f));
                g.fillRect (r);
            }
        }

        /* the level readout behind glass */
        auto ro = readout();
        g.setColour (Colour (0xff050708));
        g.fillRoundedRectangle (ro, 3);
        auto* v = vol();
        const float db = v != nullptr ? v->getVolumeDb() : 0.0f;
        glowText (g, db <= -99 ? String ("-inf") : String (db, 1), ro, Justification::centred, 14.0f);
        glass (g, ro);
    }

    void mouseDown (const MouseEvent& e) override
    {
        if (t != nullptr && e.y < 40) { s.selectTrack (t); return; }
        auto plugins = inserts();
        for (int i = 0; i <= maxSlots; ++i)
        {
            if (! slot (i).contains (e.position)) continue;
            if (i < plugins.size())
            {
                te::Plugin::Ptr p = plugins[i];
                if (e.mods.isPopupMenu())
                {
                    PopupMenu m;
                    m.addItem ("Open", [p] { openPluginWindow (*p); });
                    m.addItem ("Bypass", true, ! p->isEnabled(), [this, p] { p->setEnabled (! p->isEnabled()); repaint(); });
                    m.addSeparator();
                    m.addItem ("Remove", ! Session::isMasteringPlugin (*p), false, [this, p] { p->deleteFromParent(); s.changed(); });
                    m.showMenuAsync ({});
                }
                else openPluginWindow (*p);
            }
            else if (i == plugins.size())
            {
                host.showEffectMenu ([this] (const PluginDescription& d) {
                    if (t != nullptr) s.addEffect (*t, d);
                    else if (auto p = s.edit->getPluginCache().createNewPlugin (te::ExternalPlugin::xmlTypeName, d))
                    { s.edit->getMasterPluginList().insertPlugin (p, -1, nullptr); s.changed(); }
                });
            }
            return;
        }
    }

private:
    Session& s;
    Host& host;
    te::AudioTrack* t;
    int idx;
    ArtKnob pan;
    ArtFader fader;
    CapButton mute, solo;
    te::LevelMeasurer::Client client;
    te::LevelMeasurer* measurer = nullptr;
    float level[2] = { -100.0f, -100.0f }, shownLevel[2] = { 1.0f, 1.0f };
    static constexpr int slotH = 22, maxSlots = 6;

    te::VolumeAndPanPlugin* vol() const { return t != nullptr ? t->getVolumePlugin() : s.edit->getMasterVolumePlugin().get(); }

    Array<te::Plugin*> inserts() const
    {
        Array<te::Plugin*> out;
        auto& list = t != nullptr ? t->pluginList : s.edit->getMasterPluginList();
        for (auto* p : list)
            if (dynamic_cast<te::VolumeAndPanPlugin*> (p) == nullptr && dynamic_cast<te::LevelMeterPlugin*> (p) == nullptr)
                out.add (p);
        return out;
    }

    Rectangle<float> slot (int i) const { return { 6.0f, 40.0f + (float) (i * slotH), (float) getWidth() - 12.0f, (float) slotH - 3.0f }; }
    Rectangle<float> meterArea() const { auto f = fader.getBounds().toFloat(); return { f.getRight() + 2, f.getY() + 8, 20, f.getHeight() - 16 }; }
    Rectangle<float> readout() const { return getLocalBounds().reduced (8).removeFromBottom (26).toFloat(); }
};

/* =============================================================================== MixView === */
MixView::MixView (Session& se, Host& h) : s (se), host (h)
{
    s.addChangeListener (this);
    rebuild();
    startTimerHz (30);
}

MixView::~MixView() { s.removeChangeListener (this); }

void MixView::changeListenerCallback (ChangeBroadcaster*)
{
    Array<te::EditItemID> ids;
    for (auto* t : s.tracks()) ids.add (t->itemID);
    if (ids != shown) rebuild();
    for (auto* st : strips) st->repaint();
    if (master) master->repaint();
}

void MixView::rebuild()
{
    strips.clear();
    shown.clear();
    int i = 0;
    for (auto* t : s.tracks())
    {
        shown.add (t->itemID);
        addAndMakeVisible (strips.add (new MixStrip (s, host, t, i++)));
    }
    master = std::make_unique<MixStrip> (s, host, nullptr, 99);
    addAndMakeVisible (*master);
    resized();
}

void MixView::timerCallback()
{
    for (auto* st : strips) st->tick();
    if (master) master->tick();
}

void MixView::resized()
{
    auto r = getLocalBounds();
    if (master) master->setBounds (r.removeFromRight (180));
    r.removeFromRight (8);
    const int w = strips.isEmpty() ? 0 : jlimit (96, 124, r.getWidth() / strips.size());
    for (auto* st : strips) st->setBounds (r.removeFromLeft (w));
}

void MixView::paint (Graphics& g)
{
    g.setGradientFill (ColourGradient (Colour (0xff101115), 0, 0, Colour (0xff0b0c0f), 0, (float) getHeight(), false));
    g.fillAll();
    auto free = getLocalBounds().toFloat().withTrimmedRight (190).withTrimmedLeft ((float) (strips.size() * 124));
    theme::makerTag (g, free.removeFromBottom (30).reduced (12, 4));
}
