/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
/* The mixer. One strip per track: track colour, the built-in channel (parametric EQ you grab right on the curve,
 * a compressor with four characters on one knob), inserts with our plugins first, pan, mute/solo, a long-throw fader
 * beside the meter, level and peak readouts, the name in the track colour. The master carries the MASTERING chain
 * (EQ, GLUE, STR34M1X). Compact strips for the lower zone of the TRACK view. */
#include "Views.h"

using namespace theme;

/* ----------------------------------------------------------------------------- EQ display --- */
class EqDisplay : public Component, public SettableTooltipClient
{
public:
    EqDisplay (Session& se, te::AudioTrack* tr) : s (se), t (tr)
    {
        setTooltip ("EQ: drag a point (left/right: frequency, up/down: gain), wheel: width, double-click: flat");
    }
    Colour light = GLOW;

    void paint (Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (Colour (0xff050607));
        g.fillPath (chamfer (r, 6));
        auto* eq = s.eqOf (t);
        const bool on = eq != nullptr && eq->isEnabled();
        g.setColour (Colour (0x10ffffff));
        for (float f : { 100.0f, 1000.0f, 10000.0f }) g.drawVerticalLine ((int) fToX (f), r.getY() + 2, r.getBottom() - 2);
        g.setColour (Colour (0x22ffffff));
        g.drawHorizontalLine ((int) dbToY (0), r.getX() + 2, r.getRight() - 2);
        if (eq != nullptr)
        {
            Path curve, fill;
            bool first = true;
            for (float x = 1; x < r.getWidth() - 1; x += 1.5f)
            {
                const float y = dbToY (eq->getDBGainAtFrequency (xToF (x)));
                if (first) { curve.startNewSubPath (x, y); fill.startNewSubPath (x, dbToY (0)); first = false; }
                else curve.lineTo (x, y);
                fill.lineTo (x, y);
            }
            fill.lineTo (r.getWidth() - 1, dbToY (0));
            fill.closeSubPath();
            const Colour c = on ? light : DIM;
            g.setColour (c.withAlpha (on ? 0.16f : 0.06f));
            g.fillPath (fill);
            g.setColour (c.withAlpha (on ? 0.95f : 0.5f));
            g.strokePath (curve, PathStrokeType (1.5f));
            for (int i = 0; i < 4; ++i)
            {
                auto p = node (i);
                g.setColour (i == hover || i == dragging ? Colours::white : c);
                g.fillEllipse (p.x - 3.0f, p.y - 3.0f, 6.0f, 6.0f);
            }
        }
        g.setColour (on ? light : Colour (0xff2a2f36));
        g.fillRect (5.0f, 5.0f, 5.0f, 5.0f);
        g.setColour (on ? TEXT : DIM);
        g.setFont (font (10.0f));
        g.drawText ("EQ", 13, 1, 30, 13, Justification::centredLeft);
        g.setColour (LINE_HI);
        g.strokePath (chamfer (r.reduced (0.5f), 6), PathStrokeType (1.0f));
    }

    void mouseMove (const MouseEvent& e) override { int h = nearest (e.position); if (h != hover) { hover = h; repaint(); } }
    void mouseExit (const MouseEvent&) override { hover = -1; repaint(); }

    void mouseDown (const MouseEvent& e) override
    {
        auto* eq = s.eqOf (t);
        if (eq == nullptr) return;
        if (e.x < 34 && e.y < 14) { eq->setEnabled (! eq->isEnabled()); repaint(); return; }
        dragging = nearest (e.position);
    }
    void mouseDrag (const MouseEvent& e) override
    {
        auto* eq = s.eqOf (t);
        if (eq == nullptr || dragging < 0) return;
        if (! eq->isEnabled()) eq->setEnabled (true);
        auto [f, gn, q] = params (*eq, dragging);
        f->setParameter (jlimit (20.0f, 20000.0f, xToF (e.position.x)), sendNotification);
        gn->setParameter (jlimit (-20.0f, 20.0f, yToDb (e.position.y)), sendNotification);
        repaint();
    }
    void mouseUp (const MouseEvent&) override { dragging = -1; repaint(); }
    void mouseDoubleClick (const MouseEvent& e) override
    {
        if (auto* eq = s.eqOf (t)) { int i = nearest (e.position); if (i >= 0) { std::get<1> (params (*eq, i))->setParameter (0.0f, sendNotification); repaint(); } }
    }
    void mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w) override
    {
        auto* eq = s.eqOf (t);
        int i = nearest (e.position);
        if (eq == nullptr || i < 0) return;
        auto* q = std::get<2> (params (*eq, i));
        q->setParameter (jlimit (0.1f, 4.0f, q->getCurrentValue() * (w.deltaY > 0 ? 1.15f : 1 / 1.15f)), sendNotification);
        repaint();
    }

private:
    Session& s;
    te::AudioTrack* t;
    int hover = -1, dragging = -1;
    static constexpr float range = 18.0f;

    float fToX (float f) const { return 1.0f + (float) (getWidth() - 2) * std::log (f / 20.0f) / std::log (1000.0f); }
    float xToF (float x) const { return 20.0f * std::pow (1000.0f, jlimit (0.0f, 1.0f, (x - 1.0f) / (float) (getWidth() - 2))); }
    float dbToY (float db) const { return (float) getHeight() * 0.5f - db / range * ((float) getHeight() * 0.5f - 6); }
    float yToDb (float y) const { return ((float) getHeight() * 0.5f - y) / ((float) getHeight() * 0.5f - 6) * range; }

    static std::tuple<te::AutomatableParameter*, te::AutomatableParameter*, te::AutomatableParameter*> params (StripEqPlugin& eq, int i)
    {
        switch (i)
        {
            case 0:  return { eq.loFreq.get(), eq.loGain.get(), eq.loQ.get() };
            case 1:  return { eq.midFreq1.get(), eq.midGain1.get(), eq.midQ1.get() };
            case 2:  return { eq.midFreq2.get(), eq.midGain2.get(), eq.midQ2.get() };
            default: return { eq.hiFreq.get(), eq.hiGain.get(), eq.hiQ.get() };
        }
    }
    Point<float> node (int i) const
    {
        auto* eq = s.eqOf (t);
        if (eq == nullptr) return {};
        auto [f, gn, q] = params (*eq, i);
        return { fToX (f->getCurrentValue()), dbToY (gn->getCurrentValue()) };
    }
    int nearest (Point<float> p) const
    {
        int best = -1; float bd = 1e9f;
        for (int i = 0; i < 4; ++i) { float d = node (i).getDistanceFrom (p); if (d < bd) { bd = d; best = i; } }
        return bd < 40 ? best : -1;
    }
};

/* --------------------------------------------------------------------------------- strip --- */
class MixStrip : public Component, public DragAndDropTarget
{
public:
    MixStrip (Session& se, Host& h, te::AudioTrack* track, int index, bool compactStrip)
        : s (se), host (h), t (track), idx (index), compact (compactStrip),
          pan (compactStrip ? 28.0f : 36.0f, (uint32) (500 + index * 31)), amount (36.0f, (uint32) (600 + index)),
          fader ((uint32) (700 + index * 17)), eq (se, track),
          mute ("M", (uint32) (40 + index)), solo ("S", (uint32) (80 + index)), compOn ("COMP", (uint32) (120 + index)), compType ("", (uint32) (160 + index))
    {
        addAndMakeVisible (pan);
        addAndMakeVisible (fader);
        if (t != nullptr) { addAndMakeVisible (mute); addAndMakeVisible (solo); }
        if (! compact) { addAndMakeVisible (eq); addAndMakeVisible (amount); addAndMakeVisible (compOn); addAndMakeVisible (compType); }
        if (! compact && hasSends())
            for (int b = 0; b < 2; ++b)
            {
                auto* k = sends.add (new ArtKnob (30.0f, (uint32) (800 + index * 3 + b)));
                addAndMakeVisible (k);
                k->get = [this, b] { return s.sendLevel (*t, b); };
                k->set = [this, b] (float v) { s.setSendLevel (*t, b, v); };
                k->resetTo = 0.0f;
                k->light = b == 0 ? Colour (0xff8b5cff) : Colour (0xffffb020);
                k->setTooltip (b == 0 ? "Send to the shared REVERB (the FX track appears by itself)" : "Send to the shared DELAY (the FX track appears by itself)");
            }

        fader.get = [this] { auto* v = vol(); return v != nullptr ? te::decibelsToVolumeFaderPosition (v->getVolumeDb()) : 0.0f; };
        fader.set = [this] (float x) { if (auto* v = vol()) v->setVolumeDb (te::volumeFaderPositionToDB (x)); };
        fader.scaleToPos = [] (float db) { return te::decibelsToVolumeFaderPosition (db); };
        fader.resetTo = te::decibelsToVolumeFaderPosition (0.0f);
        fader.setTooltip ("Volume (double-click: 0 dB, shift: fine, wheel)");
        pan.bipolar = true;
        pan.get = [this] { auto* v = vol(); return v != nullptr ? (v->getPan() + 1.0f) * 0.5f : 0.5f; };
        pan.set = [this] (float x) { if (auto* v = vol()) v->setPan (x * 2.0f - 1.0f); };
        pan.resetTo = 0.5f;
        pan.setTooltip ("Pan (double-click: centre)");
        mute.isOn = [this] { return t->isMuted (false); };
        mute.onClick = [this] { t->setMute (! t->isMuted (false)); };
        mute.light = WARN;
        solo.isOn = [this] { return t->isSolo (false); };
        solo.onClick = [this] { t->setSolo (! t->isSolo (false)); };

        compOn.textHeight = 10.0f;
        compOn.isOn = [this] { auto* c = s.compOf (t); return c != nullptr && c->isEnabled(); };
        compOn.onClick = [this] { if (auto* c = s.compOf (t)) c->setEnabled (! c->isEnabled()); };
        compOn.setTooltip ("Compressor on/off");
        compType.textHeight = 10.0f;
        compType.onClick = [this] {
            PopupMenu m;
            for (int i = 0; i < Session::numCompTypes; ++i)
                m.addItem (Session::compTypeName (i), true, false, [this, i] {
                    if (auto* c = s.compOf (t)) { Session::setComp (*c, i, Session::compAmount (*c)); c->setEnabled (true); repaint(); } });
            if (t != nullptr)
            {
                PopupMenu sc;
                for (auto* other : s.tracks())
                    if (other != t) sc.addItem (other->getName(), true, s.sidechainOf (*t) == other, [this, other] { s.setSidechain (*t, other); });
                m.addSeparator();
                m.addSubMenu ("Duck under (sidechain)", sc);
                m.addItem ("Sidechain off", s.sidechainOf (*t) != nullptr, false, [this] { s.setSidechain (*t, nullptr); });
            }
            m.showMenuAsync (PopupMenu::Options().withTargetComponent (compType));
        };
        /* the gate, on tracks that record a mic or a line (voice, guitar) */
        if (! compact && t != nullptr && ! Session::isInstrumentTrack (*t) && t != s.beatTrack())
        {
            addAndMakeVisible (gateOn);
            addAndMakeVisible (gateThr);
            gateOn.textHeight = 10.0f;
            gateOn.isOn = [this] { auto* g = s.gateOf (t); return g != nullptr && g->isEnabled(); };
            gateOn.onClick = [this] { if (auto* g = s.ensureGate (*t)) g->setEnabled (! g->isEnabled()); repaint(); };
            gateOn.setTooltip ("GATE: below the threshold the track goes quiet - breaths, room, hiss (opens fast, closes softly)");
            gateThr.get = [this] { auto* g = s.gateOf (t); return g != nullptr ? g->threshold->getCurrentNormalisedValue() : 0.5f; };
            gateThr.set = [this] (float v) { if (auto* g = s.ensureGate (*t)) { g->threshold->setNormalisedParameter (v, sendNotification); if (! g->isEnabled()) g->setEnabled (true); } };
            gateThr.text = [this] { auto* g = s.gateOf (t); return g != nullptr ? String (roundToInt (g->threshold->getCurrentValue())) : String ("-45"); };
            gateThr.resetTo = 0.5f;
            gateThr.setTooltip ("Gate threshold: higher = more is cut");
        }
        /* PUMP: the sidechain feel in one click, on everything but the drums */
        if (! compact && t != nullptr && t != s.beatTrack())
        {
            addAndMakeVisible (pumpOn);
            addAndMakeVisible (pumpDepth);
            pumpOn.textHeight = 10.0f;
            pumpOn.isOn = [this] { auto* g = s.pumpOf (t); return g != nullptr && g->isEnabled(); };
            pumpOn.onClick = [this] { if (auto* g = s.ensurePump (*t)) g->setEnabled (! g->isEnabled()); repaint(); };
            pumpOn.onRightClick = [this] { pumpMenu(); };
            pumpOn.setTooltip ("PUMP: ducks in time like a sidechained kick - no routing. Right-click: rate and shape");
            pumpDepth.get = [this] { auto* g = s.pumpOf (t); return g != nullptr ? g->depth->getCurrentNormalisedValue() : 0.7f; };
            pumpDepth.set = [this] (float v) { if (auto* g = s.ensurePump (*t)) { g->depth->setNormalisedParameter (v, sendNotification); if (! g->isEnabled()) g->setEnabled (true); } };
            pumpDepth.text = [this] { auto* g = s.pumpOf (t); return g != nullptr ? String (roundToInt (g->depth->getCurrentValue() * 100)) : String ("70"); };
            pumpDepth.resetTo = 0.7f;
            pumpDepth.setTooltip ("Pump depth: how far it ducks");
        }
        compType.setTooltip ("Compressor character: GLUE (bus), DRUMS, SYNTH, VOX/GTR - or duck under another track (drag its name here)");
        compType.light = WARN;
        compType.isOn = [this] { return t != nullptr && s.sidechainOf (*t) != nullptr; };
        amount.get = [this] { auto* c = s.compOf (t); return c != nullptr ? Session::compAmount (*c) : 0.0f; };
        amount.set = [this] (float v) { if (auto* c = s.compOf (t)) { Session::setComp (*c, Session::compType (*c), v); if (! c->isEnabled() && v > 0.02f) c->setEnabled (true); } };
        amount.resetTo = 0.3f;
        amount.setTooltip ("How much it compresses (make-up gain follows)");
        if (t != nullptr) { const Colour c = s.colourOf (*t); eq.light = c; fader.light = c; pan.light = c; amount.light = c; }
        keepTrack = t;
        attach();
    }

    ~MixStrip() override { detach(); }

    /* the meter's source is held while attached: a track or its meter plugin deleted meanwhile stays valid until
       the strip lets go. The master meter lives in the playback context, which the engine rebuilds when the
       audio interface changes: then the old one is simply dropped (it took its clients with it) */
    void attach()
    {
        detach();
        if (t != nullptr) { if (auto* lm = t->getLevelMeterPlugin()) { meterPlug = lm; measurer = &lm->measurer; } }
        else if (auto* ctx = s.edit->getCurrentPlaybackContext()) { context = ctx; measurer = &ctx->masterLevels; }
        if (measurer != nullptr) measurer->addClient (client);
    }
    void detach()
    {
        if (measurer != nullptr && (t != nullptr || context == s.edit->getCurrentPlaybackContext())) measurer->removeClient (client);
        measurer = nullptr; meterPlug = nullptr; context = nullptr;
    }

    void tick()
    {
        if (t == nullptr && measurer != nullptr && context != s.edit->getCurrentPlaybackContext()) { measurer = nullptr; context = nullptr; }
        if (measurer == nullptr && t == nullptr) attach();
        for (int c = 0; c < 2; ++c)
        {
            const float db = client.getAndClearAudioLevel (c).dB;
            level[c] = db > level[c] ? db : jmax (-100.0f, level[c] - 1.2f);
            if (level[c] > peak) { peak = level[c]; peakHold = 60; }
        }
        if (--peakHold < 0) peak = jmax (-100.0f, peak - 0.6f);
        if (level[0] == shown[0] && level[1] == shown[1] && peak == shown[2]) return;   /* idle: no repaint */
        shown[0] = level[0]; shown[1] = level[1]; shown[2] = peak;
        repaint (meterArea().toNearestInt().expanded (3));
        repaint (readouts().toNearestInt());
    }

    /* laid out from the bottom like Cubase's MixConsole: name, readouts, a fader of sensible length (not the whole
       height), mute/solo, pan; the channel section and the inserts take what is left above */
    void resized() override
    {
        auto r = getLocalBounds().reduced (5, 0);
        r.removeFromTop (topH());
        r.removeFromBottom (nameH());
        r.removeFromBottom (24);                                      /* readouts */
        const int faderH = jlimit (compact ? 120 : 170, compact ? 210 : 290, (int) ((float) getHeight() * (compact ? 0.62f : 0.36f)));
        fader.setBounds (r.removeFromBottom (faderH).withTrimmedRight (compact ? 14 : 20));
        r.removeFromBottom (4);
        auto ms = r.removeFromBottom (24);
        if (t != nullptr)
        {
            mute.setBounds (ms.removeFromLeft (ms.getWidth() / 2).reduced (2, 1));
            solo.setBounds (ms.reduced (2, 1));
        }
        pan.setBounds (r.removeFromBottom (compact ? 34 : 44).withSizeKeepingCentre (compact ? 34 : 46, compact ? 34 : 44));
        r.removeFromBottom (6);
        if (! sends.isEmpty())
        {
            auto sr = r.removeFromBottom (46);
            sendRow = sr;
            sends[0]->setBounds (sr.removeFromLeft (sr.getWidth() / 2).withTrimmedTop (12));
            sends[1]->setBounds (sr.withTrimmedTop (12));
            r.removeFromBottom (4);
        }
        if (! compact)
        {
            const int extra = (gateOn.isVisible() ? 36 : 0) + (pumpOn.isVisible() ? 36 : 0);
            const int eqH = jlimit (62, 130, r.getHeight() - (5 + 44 + 6 + extra + 4 * slotH));
            eq.setBounds (r.removeFromTop (eqH));
            r.removeFromTop (5);
            auto row = r.removeFromTop (44);
            amount.setBounds (row.removeFromRight (44));
            row.removeFromRight (3);
            compOn.setBounds (row.removeFromTop (22).reduced (0, 1));
            compType.setBounds (row.reduced (0, 1));
            if (gateOn.isVisible())
            {
                r.removeFromTop (4);
                auto grow = r.removeFromTop (32);
                gateThr.setBounds (grow.removeFromRight (44));
                grow.removeFromRight (3);
                gateOn.setBounds (grow.reduced (0, 5));
            }
            if (pumpOn.isVisible())
            {
                r.removeFromTop (4);
                auto prow = r.removeFromTop (32);
                pumpDepth.setBounds (prow.removeFromRight (44));
                prow.removeFromRight (3);
                pumpOn.setBounds (prow.reduced (0, 5));
            }
            r.removeFromTop (6);
            numSlots = jlimit (0, 8, r.getHeight() / slotH);
            slotTop = r.getY();
        }
    }

    void paint (Graphics& g) override
    {
        auto b = getLocalBounds();
        const bool sel = t != nullptr && t == s.selectedTrack();
        coat (g, b, getTopLevelComponent()->getLocalBounds(), (uint32) (60 + idx), sel ? COAT_HI : COAT);
        const Colour col = t != nullptr ? s.colourOf (*t) : GLOW;
        g.setColour (col);
        g.fillRect (b.removeFromTop (3));
        g.setColour (Colour (0xff000000));
        g.drawVerticalLine (getWidth() - 1, 0, (float) getHeight());

        if (t == nullptr && ! compact)
        {
            auto mr = Rectangle<float> (6, 5, (float) getWidth() - 12, 15);
            g.setColour (GLOW.withAlpha (0.15f));
            g.fillRoundedRectangle (mr, 4);
            print (g, "OPEN MASTERING", mr, Justification::centred, 10.5f, GLOW);
        }

        if (! compact)
        {
            if (auto* c = s.compOf (t)) compType.text = Session::compTypeName (Session::compType (*c));
            if (t != nullptr) if (auto* src = s.sidechainOf (*t)) compType.text = "DUCK " + src->getName();
            auto plugins = inserts();
            const bool hasMastering = t != nullptr || std::any_of (plugins.begin(), plugins.end(), [] (auto* p) { return Session::isStreamPlugin (*p); });
            for (int i = 0; i < slots(); ++i)
            {
                auto r = slot (i);
                g.setColour (Colour (0xff08090b));
                g.fillRect (r);
                g.setColour (LINE);
                g.drawRect (r, 1.0f);
                g.setFont (font (10.5f, false));
                if (i < plugins.size())
                {
                    auto* p = plugins[i];
                    const bool inst = p->isSynth() || dynamic_cast<te::SamplerPlugin*> (p) != nullptr;
                    g.setColour ((inst ? col : p->isEnabled() ? GLOW : DIM).withAlpha (0.9f));
                    g.fillRect (r.withWidth (2.0f));
                    g.setColour (p->isEnabled() ? TEXT : DIM);
                    g.drawFittedText (p->getName(), r.reduced (6, 0).toNearestInt(), Justification::centredLeft, 1, 0.8f);
                }
                else if (! hasMastering && i == plugins.size())
                {
                    g.setColour (DIM);
                    g.drawFittedText ("STR34M1X: get it in P0RT4L", r.reduced (5, 0).toNearestInt(), Justification::centredLeft, 1, 0.7f);
                }
                else if (i == plugins.size() + (hasMastering ? 0 : 1) && s.pro())
                {
                    g.setColour (DIM);
                    g.drawText ("+ INSERT", r, Justification::centred);
                }
            }
        }

        if (! sends.isEmpty())
        {
            print (g, "REVERB", sendRow.toFloat().removeFromLeft (sendRow.getWidth() * 0.5f).withHeight (12), Justification::centred, 9.0f, DIM);
            print (g, "DELAY", sendRow.toFloat().withTrimmedLeft (sendRow.getWidth() * 0.5f).withHeight (12), Justification::centred, 9.0f, DIM);
        }
        if (dragHover) { g.setColour (WARN.withAlpha (0.25f)); g.fillRect (compArea()); g.setColour (WARN); g.drawRect (compArea(), 1.5f); }

        /* the meter: two slim bars, light rising into warm and red, a peak line */
        auto m = meterArea();
        g.setColour (Colour (0xff040405));
        g.fillRect (m);
        for (int c = 0; c < 2; ++c)
        {
            auto bar = m.reduced (1).withWidth ((m.getWidth() - 3) / 2).translated ((float) c * (m.getWidth() - 1) / 2, 0);
            const float norm = dbToNorm (level[c]);
            auto lit = bar.withTop (bar.getBottom() - norm * bar.getHeight());
            ColourGradient gr (GLOW.darker (0.5f), 0, bar.getBottom(), REC, 0, bar.getY(), false);
            gr.addColour (jlimit (0.01, 0.98, (double) dbToNorm (-6.0f)), GLOW.interpolatedWith (Colours::white, 0.3f));
            gr.addColour (jlimit (0.02, 0.99, (double) dbToNorm (-1.5f)), WARN);
            g.setGradientFill (gr);
            g.fillRect (lit);
            g.setColour (Colour (0x08ffffff));
            g.fillRect (bar.withBottom (lit.getY()));
        }
        if (peak > -90)
        {
            const float py = m.getBottom() - dbToNorm (peak) * m.getHeight();
            g.setColour (peak > -0.1f ? REC : TEXT);
            g.fillRect (m.getX(), py, m.getWidth(), 1.5f);
        }

        auto ro = readouts();
        auto* v = vol();
        const float db = v != nullptr ? v->getVolumeDb() : 0.0f;
        g.setColour (Colour (0xff040405));
        g.fillRect (ro);
        g.setFont (mono (compact ? 10.0f : 11.5f));
        auto left = ro.withWidth (ro.getWidth() * 0.5f), right = ro.withTrimmedLeft (ro.getWidth() * 0.5f);
        g.setColour (GLOW);
        g.drawText (db <= -99 ? String ("-inf") : String (db, 1), left, Justification::centred);
        g.setColour (peak > -0.1f ? REC : DIM);
        g.drawText (peak <= -90 ? String ("-") : String (peak, 1), right, Justification::centred);
        g.setColour (LINE);
        g.drawVerticalLine ((int) right.getX(), ro.getY() + 3, ro.getBottom() - 3);

        auto name = getLocalBounds().removeFromBottom (nameH()).toFloat();
        g.setColour (t != nullptr ? col.withAlpha (sel ? 1.0f : 0.8f) : Colour (0xff1c2026));
        g.fillRect (name.reduced (1, 1));
        const String label = t != nullptr ? t->getName() : String ("MASTER");
        print (g, label, name.reduced (4, 0), Justification::centred, compact ? 10.5f : 12.0f, t != nullptr ? Colour (0xff050607) : TEXT);
    }

    /* drag a track's name onto another track's compressor: the second one ducks under the first (sidechain) */
    void mouseDrag (const MouseEvent& e) override
    {
        if (t != nullptr && e.mouseDownPosition.y > getHeight() - nameH() && e.getDistanceFromDragStart() > 6)
            if (auto* c = DragAndDropContainer::findParentDragContainerFor (this))
                if (! c->isDragAndDropActive()) c->startDragging ("track:" + t->itemID.toString(), this);
    }
    Rectangle<float> compArea() const { return compOn.getBounds().getUnion (compType.getBounds()).getUnion (amount.getBounds()).toFloat().expanded (3); }
    bool isInterestedInDragSource (const SourceDetails& d) override { return t != nullptr && ! compact && d.description.toString().startsWith ("track:") && d.sourceComponent.get() != this; }
    /* dropped on the COMP: sidechain; anywhere else on a strip: the dragged channel moves to this place (Cubase) */
    void itemDragMove (const SourceDetails& d) override
    {
        const bool h = compArea().contains (d.localPosition.toFloat());
        const int side = h ? 0 : (d.localPosition.x < getWidth() / 2 ? -1 : 1);
        if (h != dragHover || side != dropSide) { dragHover = h; dropSide = side; repaint(); }
    }
    void itemDragExit (const SourceDetails&) override { dragHover = false; dropSide = 0; repaint(); }
    void itemDropped (const SourceDetails& d) override
    {
        dragHover = false;
        const int side = dropSide;
        dropSide = 0;
        const auto id = te::EditItemID::fromVar (d.description.toString().fromFirstOccurrenceOf ("track:", false, false));
        if (auto* src = dynamic_cast<te::AudioTrack*> (te::findTrackForID (*s.edit, id)); src != nullptr)
        {
            if (compArea().contains (d.localPosition.toFloat())) s.setSidechain (*t, src);
            else if (side != 0) s.moveTrackNextTo (*src, *t, side > 0);
        }
        repaint();
    }
    void paintOverChildren (Graphics& g) override
    {
        if (dropSide == 0) return;
        const float x = dropSide < 0 ? 1.5f : (float) getWidth() - 1.5f;
        g.setColour (theme::GLOW.withAlpha (0.25f));
        g.fillRect (Rectangle<float> (dropSide < 0 ? 0.0f : (float) getWidth() - 10.0f, 0, 10.0f, (float) getHeight()));
        g.setColour (theme::GLOW);
        g.drawLine (x, 0, x, (float) getHeight(), 3.0f);
    }

    void mouseDown (const MouseEvent& e) override
    {
        if (t != nullptr && e.y > getHeight() - nameH())
        {
            s.selectTrack (t);
            if (e.mods.isPopupMenu())
            {
                /* the strip's VCA: none, one of the VCAs, or a new one */
                PopupMenu m, v;
                const int cur = s.vcaOf (*t);
                v.addItem ("None", true, cur == 0, [this] { s.assignVca (*t, 0); });
                for (auto& x : s.vcas()) v.addItem (x.name, true, cur == x.id, [this, id = x.id] { s.assignVca (*t, id); });
                v.addSeparator();
                v.addItem ("New VCA", [this] { s.assignVca (*t, s.addVca()); });
                m.addSubMenu ("VCA", v);
                m.showMenuAsync ({});
            }
            return;
        }
        if (t == nullptr && ! compact && e.y < 22) { if (onOpenMastering) onOpenMastering(); return; }
        if (compact) return;
        auto plugins = inserts();
        for (int i = 0; i < slots(); ++i)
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
            else if (s.pro())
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

public:
    std::function<void()> onOpenMastering;
private:
    Session& s;
    Host& host;
    te::AudioTrack* t;
    int idx;
    bool compact;
    void pumpMenu()
    {
        auto* g = s.ensurePump (*t);
        if (g == nullptr) return;
        PopupMenu m, rate, shape;
        for (int i = 0; i < PumpDsp::numRates; ++i) rate.addItem (PumpDsp::rateName (i), true, g->getRate() == i, [this, i] { if (auto* p = s.pumpOf (t)) { p->setRate (i); p->setEnabled (true); } repaint(); });
        for (int i = 0; i < PumpDsp::numShapes; ++i) shape.addItem (PumpDsp::shapeName (i), true, g->getShape() == i, [this, i] { if (auto* p = s.pumpOf (t)) { p->setShape (i); p->setEnabled (true); } repaint(); });
        m.addSubMenu (String ("Rate: ") + PumpDsp::rateName (g->getRate()), rate);
        m.addSubMenu (String ("Shape: ") + PumpDsp::shapeName (g->getShape()), shape);
        m.addSeparator();
        m.addItem ("PUMP all synth tracks like this", [this] { s.pumpAllLike (*t); });
        m.addItem ("PUMP off everywhere", [this] { s.pumpAllOff(); });
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (pumpOn));
    }
    ArtKnob pan, amount, gateThr { 30.0f, 900u }, pumpDepth { 30.0f, 902u };
    ArtFader fader;
    EqDisplay eq;
    CapButton mute, solo, compOn, compType, gateOn { "GATE", 901u }, pumpOn { "PUMP", 903u };
    OwnedArray<ArtKnob> sends;
    Rectangle<int> sendRow;
    bool dragHover = false;
    int dropSide = 0;   /* -1: lands left of this strip, 1: right of it */
    bool hasSends() const { return t != nullptr && ! Session::isReturnTrack (*t); }
    te::LevelMeasurer::Client client;
    te::LevelMeasurer* measurer = nullptr;
    te::Plugin::Ptr meterPlug;                 /* keeps a track's meter alive while attached */
    te::EditPlaybackContext* context = nullptr;
    te::Track::Ptr keepTrack;                  /* the track stays valid while this strip shows it */
    float level[2] = { -100.0f, -100.0f }, peak = -100.0f, shown[3] = { 1, 1, 1 };
    int peakHold = 0;
    static constexpr int slotH = 20;

    int topH() const { return t == nullptr && ! compact ? 22 : 8; }
    int numSlots = 5, slotTop = 120;
    int slots() const { return s.pro() ? numSlots : jmin (1, numSlots); }
    int nameH() const { return compact ? 22 : 28; }
    static float dbToNorm (float db) { return jlimit (0.0f, 1.0f, te::decibelsToVolumeFaderPosition (db)); }
    te::VolumeAndPanPlugin* vol() const { return t != nullptr ? t->getVolumePlugin() : s.edit->getMasterVolumePlugin().get(); }

    Array<te::Plugin*> inserts() const
    {
        Array<te::Plugin*> out;
        auto& list = t != nullptr ? t->pluginList : s.edit->getMasterPluginList();
        for (auto* p : list)
            if (dynamic_cast<te::VolumeAndPanPlugin*> (p) == nullptr && dynamic_cast<te::LevelMeterPlugin*> (p) == nullptr && ! Session::isHiddenPlugin (*p)
                && dynamic_cast<te::AuxSendPlugin*> (p) == nullptr && dynamic_cast<te::AuxReturnPlugin*> (p) == nullptr)
                out.add (p);
        return out;
    }

    Rectangle<float> slot (int i) const
    {
        const float y0 = (float) slotTop;
        return { 5.0f, y0 + (float) (i * slotH), (float) getWidth() - 10.0f, (float) slotH - 2.0f };
    }
    Rectangle<float> meterArea() const
    {
        auto f = fader.getBounds().toFloat();
        const float w = compact ? 9.0f : 12.0f;
        return { f.getRight() + 2, f.getY() + fader.top() - 2, w, fader.travel() + 4 };
    }
    Rectangle<float> readouts() const
    {
        auto f = fader.getBounds();
        return Rectangle<int> (4, f.getBottom() + 2, getWidth() - 8, 19).toFloat();
    }
};

/* =============================================================================== MixView === */
/* a VCA: only a fader (relative to its members' own), its name and how many it moves */
/* a GROUP's channel: the members play through it - fader, pan, M/S, its effects, a meter (Cubase's group channel) */
class GroupStrip : public Component, public SettableTooltipClient
{
public:
    GroupStrip (Session& se, Host& h, te::FolderTrack& folder, int index)
        : s (se), host (h), g (&folder), fader ((uint32) (900 + index * 13)), pan (34.0f, (uint32) (950 + index)),
          mute ("M", (uint32) (960 + index)), solo ("S", (uint32) (970 + index))
    {
        for (auto* c : { (Component*) &fader, (Component*) &pan, (Component*) &mute, (Component*) &solo }) addAndMakeVisible (c);
        const Colour gc = s.groupColour (folder);
        fader.light = gc; pan.light = gc;
        fader.get = [this] { auto* v = g->getVolumePlugin(); return v != nullptr ? te::decibelsToVolumeFaderPosition (v->getVolumeDb()) : 0.0f; };
        fader.set = [this] (float x) { if (auto* v = g->getVolumePlugin()) v->setVolumeDb (te::volumeFaderPositionToDB (x)); repaint(); };
        fader.scaleToPos = [] (float db) { return te::decibelsToVolumeFaderPosition (db); };
        fader.resetTo = te::decibelsToVolumeFaderPosition (0.0f);
        fader.setTooltip ("GROUP: all its tracks together (double-click: 0 dB)");
        pan.bipolar = true;
        pan.get = [this] { auto* v = g->getVolumePlugin(); return v != nullptr ? (v->getPan() + 1.0f) * 0.5f : 0.5f; };
        pan.set = [this] (float x) { if (auto* v = g->getVolumePlugin()) v->setPan (x * 2.0f - 1.0f); };
        pan.resetTo = 0.5f;
        mute.isOn = [this] { return g->isMuted (false); };
        mute.onClick = [this] { g->setMute (! g->isMuted (false)); };
        mute.light = WARN;
        solo.isOn = [this] { return g->isSolo (false); };
        solo.onClick = [this] { g->setSolo (! g->isSolo (false)); };
        setTooltip ("GROUP: its tracks play through here - click + INSERT for an effect on the whole group (reverb on all synths, glue on all drums)");
        for (auto* p : g->pluginList)
            if (auto* lm = dynamic_cast<te::LevelMeterPlugin*> (p)) { meterPlug = lm; measurer = &lm->measurer; measurer->addClient (client); break; }
    }
    ~GroupStrip() override { if (measurer != nullptr) measurer->removeClient (client); }

    void tick()
    {
        for (int c = 0; c < 2; ++c)
        {
            const float db = client.getAndClearAudioLevel (c).dB;
            level[c] = db > level[c] ? db : jmax (-100.0f, level[c] - 1.2f);
        }
        if (level[0] == shown[0] && level[1] == shown[1]) return;
        shown[0] = level[0]; shown[1] = level[1];
        repaint (meter().toNearestInt().expanded (2));
    }

    Array<te::Plugin*> effects() const
    {
        Array<te::Plugin*> out;
        for (auto* p : g->pluginList)
            if (dynamic_cast<te::VolumeAndPanPlugin*> (p) == nullptr && dynamic_cast<te::LevelMeterPlugin*> (p) == nullptr) out.add (p);
        return out;
    }
    /* insert slots like every channel: as many as fit above the pan knob */
    int numSlots() const { return jlimit (1, 8, (pan.getY() - 40) / 20); }
    Rectangle<float> slot (int i) const { return { 5.0f, 34.0f + (float) i * 20.0f, (float) getWidth() - 10.0f, 18.0f }; }
    Rectangle<float> meter() const { auto f = fader.getBounds().toFloat(); return { f.getRight() + 2.0f, f.getY() + 14.0f, 10.0f, f.getHeight() - 28.0f }; }

    void paint (Graphics& gr) override
    {
        auto r = getLocalBounds().toFloat().reduced (1, 0);
        coat (gr, r.toNearestInt(), getTopLevelComponent()->getLocalBounds(), 400);
        const Colour gc = s.groupColour (*g);
        gr.setColour (gc.withAlpha (0.08f)); gr.fillRect (r);
        print (gr, "GROUP  " + String (g->getAllSubTracks (false).size()), r.withHeight (28.0f), Justification::centred, 10.0f, DIM);
        auto fxs = effects();
        for (int i = 0; i < numSlots(); ++i)
        {
            auto sr = slot (i);
            gr.setColour (Colour (0xff08090b)); gr.fillRect (sr);
            gr.setColour (LINE); gr.drawRect (sr, 1.0f);
            if (i < fxs.size())
            {
                gr.setColour ((fxs[i]->isEnabled() ? GLOW : DIM).withAlpha (0.9f)); gr.fillRect (sr.withWidth (2.0f));
                gr.setColour (fxs[i]->isEnabled() ? TEXT : DIM); gr.setFont (font (10.5f, false));
                gr.drawFittedText (fxs[i]->getName(), sr.reduced (6, 0).toNearestInt(), Justification::centredLeft, 1, 0.8f);
            }
            else if (i == fxs.size()) { gr.setColour (DIM); gr.setFont (font (10.5f, false)); gr.drawText ("+ INSERT", sr, Justification::centred); }
        }
        auto m = meter();
        gr.setColour (Colour (0xff040405)); gr.fillRect (m);
        for (int c = 0; c < 2; ++c)
        {
            auto bar = m.reduced (1).withWidth ((m.getWidth() - 3) / 2).translated ((float) c * (m.getWidth() - 1) / 2, 0);
            const float norm = jlimit (0.0f, 1.0f, te::decibelsToVolumeFaderPosition (level[c]));
            gr.setColour (level[c] > -1.0f ? WARN : GLOW);
            gr.fillRect (bar.withTop (bar.getBottom() - norm * bar.getHeight()));
        }
        auto nm = r.removeFromBottom (32.0f);
        gr.setColour (gc.withAlpha (0.9f)); gr.fillRect (nm);
        print (gr, g->getName(), nm.reduced (4, 0), Justification::centred, 11.0f, Colour (0xff0b0c0e));
        auto* v = g->getVolumePlugin();
        const float db = v != nullptr ? v->getVolumeDb() : 0.0f;
        print (gr, db <= -95.0f ? String ("-inf") : String (db, 1), r.removeFromBottom (24.0f), Justification::centred, 11.0f, GLOW);
    }
    void resized() override
    {
        auto r = getLocalBounds().withTrimmedBottom (56);
        const int fh = jlimit (150, 290, (int) (getHeight() * 0.36f));
        fader.setBounds (r.removeFromBottom (fh).reduced (20, 0).translated (-6, 0));
        r.removeFromBottom (4);
        auto ms = r.removeFromBottom (24).reduced (6, 0);
        mute.setBounds (ms.removeFromLeft (ms.getWidth() / 2).reduced (2, 1));
        solo.setBounds (ms.reduced (2, 1));
        pan.setBounds (r.removeFromBottom (44).withSizeKeepingCentre (44, 44));

    }
    void mouseDown (const MouseEvent& e) override
    {
        auto fxs = effects();
        for (int i = 0; i < numSlots(); ++i)
            if (slot (i).contains (e.position) && i >= fxs.size())
            {
                host.showEffectMenu ([this] (const PluginDescription& d) { s.addEffect (*g, d); repaint(); });
                return;
            }
        for (int i = 0; i < fxs.size() && i < numSlots(); ++i)
            if (slot (i).contains (e.position))
            {
                te::Plugin::Ptr p (fxs[i]);
                if (! e.mods.isPopupMenu()) { openPluginWindow (*p); return; }
                PopupMenu m;
                m.addItem ("Open", [p] { openPluginWindow (*p); });
                m.addItem ("Bypass", true, ! p->isEnabled(), [this, p] { p->setEnabled (! p->isEnabled()); repaint(); });
                m.addSeparator();
                m.addItem ("Remove", [this, p] { p->deleteFromParent(); s.changed(); repaint(); });
                m.showMenuAsync ({});
                return;
            }
        if (e.mods.isPopupMenu())
        {
            te::FolderTrack::Ptr keep (g);
            PopupMenu m;
            m.addItem ("Ungroup (the tracks stay)", [this, keep] { s.ungroup (*keep); });
            m.showMenuAsync ({});
        }
    }
private:
    Session& s;
    Host& host;
    te::FolderTrack::Ptr g;
    te::Plugin::Ptr meterPlug;
    te::LevelMeasurer* measurer = nullptr;
    te::LevelMeasurer::Client client;
    float level[2] { -100.0f, -100.0f }, shown[2] { 1.0f, 1.0f };
    ArtFader fader;
    ArtKnob pan;
    CapButton mute, solo;
};

class VcaStrip : public Component
{
public:
    VcaStrip (Session& se, int vcaId, bool compactView) : s (se), id (vcaId), compact (compactView)
    {
        addAndMakeVisible (fader);
        fader.light = Colour (0xffffb020);
        fader.get = [this] { for (auto& v : s.vcas()) if (v.id == id) return te::decibelsToVolumeFaderPosition (v.db); return 0.0f; };
        fader.set = [this] (float x) { s.setVcaDb (id, te::volumeFaderPositionToDB (x)); repaint(); };
        fader.scaleToPos = [] (float db) { return te::decibelsToVolumeFaderPosition (db); };
        fader.resetTo = te::decibelsToVolumeFaderPosition (0.0f);
        fader.setTooltip ("VCA: moves all its tracks together; their own faders stay (double-click: 0 dB)");
    }
    void paint (Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (1, 0);
        coat (g, r.toNearestInt(), getTopLevelComponent()->getLocalBounds(), 300 + id);
        String name = "VCA";
        float db = 0;
        for (auto& v : s.vcas()) if (v.id == id) { name = v.name; db = v.db; }
        auto nm = r.removeFromBottom (32.0f);
        g.setColour (Colour (0xffffb020).withAlpha (0.85f));
        g.fillRect (nm);
        print (g, name.toUpperCase(), nm, Justification::centred, 11.0f, Colour (0xff0b0c0e));
        print (g, String (s.vcaMembers (id)) + " TRACKS", r.removeFromTop (26.0f), Justification::centred, 10.0f, DIM);
        print (g, db <= -95.0f ? String ("-inf") : String (db, 1), r.removeFromBottom (24.0f), Justification::centred, 11.0f, GLOW);
    }
    void resized() override
    {
        auto r = getLocalBounds().withTrimmedTop (30).withTrimmedBottom (60);
        const int fh = jlimit (170, 290, (int) (getHeight() * 0.36f));
        fader.setBounds (r.removeFromBottom (fh).reduced (compact ? 14 : 24, 0));
    }
    void mouseDown (const MouseEvent& e) override
    {
        if (! e.mods.isPopupMenu() && e.y < getHeight() - 32) return;
        PopupMenu m;
        m.addItem ("Rename ...", [this] {
            auto* w = new AlertWindow ("Rename VCA", {}, MessageBoxIconType::NoIcon);
            String cur; for (auto& v : s.vcas()) if (v.id == id) cur = v.name;
            w->addTextEditor ("n", cur);
            w->addButton ("OK", 1, KeyPress (KeyPress::returnKey));
            w->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));
            w->enterModalState (true, ModalCallbackFunction::create ([this, w] (int r) { if (r == 1) s.renameVca (id, w->getTextEditorContents ("n")); }), true);
        });
        m.addItem ("Delete VCA", [this] { s.deleteVca (id); });
        m.showMenuAsync ({});
    }
private:
    Session& s;
    int id;
    bool compact;
    ArtFader fader { 900 };
};

MixView::MixView (Session& se, Host& h, bool compactView) : s (se), host (h), compact (compactView)
{
    /* another song is about to replace this one: let go of its meters and tracks first (they die with it) */
    s.beforeSongChange.push_back ([this] { order.clear(); strips.clear(); groupStrips.clear(); shownGroups.clear(); master.reset(); shown.clear(); });
    addAndMakeVisible (viewport);
    viewport.setViewedComponent (&content, false);
    viewport.setScrollBarsShown (false, true);
    viewport.setScrollBarThickness (8);
    s.addChangeListener (this);
    rebuild();
    startTimerHz (30);
}

MixView::~MixView() { s.removeChangeListener (this); }

void MixView::changeListenerCallback (ChangeBroadcaster*)
{
    Array<te::EditItemID> ids;
    for (auto* t : s.tracks()) ids.add (t->itemID);
    Array<int> v;
    for (auto& x : s.vcas()) v.add (x.id);
    Array<te::EditItemID> gids;
    for (auto* gt : s.groups()) gids.add (gt->itemID);
    if (ids != shown || shownPro != s.pro() || v != shownVcas || gids != shownGroups) rebuild();
    for (auto* st : groupStrips) st->repaint();
    for (auto* st : vcaStrips) st->repaint();
    for (auto* st : strips) st->repaint();
    if (master) master->repaint();
}

void MixView::rebuild()
{
    order.clear();
    strips.clear();
    shown.clear();
    groupStrips.clear();
    shownGroups.clear();
    shownPro = s.pro();
    int i = 0, gi = 0;
    std::map<te::FolderTrack*, GroupStrip*> made;
    for (auto* gt : s.groups()) { shownGroups.add (gt->itemID); made[gt] = groupStrips.add (new GroupStrip (s, host, *gt, gi++)); content.addAndMakeVisible (made[gt]); }
    auto ts = s.tracks();
    for (int k = 0; k < ts.size(); ++k)
    {
        auto* t = ts[k];
        shown.add (t->itemID);
        auto* st = strips.add (new MixStrip (s, host, t, i++, compact));
        content.addAndMakeVisible (st);
        order.add (st);
        /* a group ends here when the next track is not in it any more: its channel follows (inner groups first) */
        auto chain = s.groupChain (*t);
        auto next = k + 1 < ts.size() ? s.groupChain (*ts[k + 1]) : Array<te::FolderTrack*>();
        for (int c = chain.size(); --c >= 0;)
            if (! next.contains (chain[c]) && made.count (chain[c]) > 0) order.add (made[chain[c]]);
    }
    vcaStrips.clear();
    shownVcas.clear();
    for (auto& v : s.vcas()) { shownVcas.add (v.id); content.addAndMakeVisible (vcaStrips.add (new VcaStrip (s, v.id, compact))); }
    master = std::make_unique<MixStrip> (s, host, nullptr, 99, compact);
    master->onOpenMastering = [this] { openMastering (true); };
    addAndMakeVisible (*master);
    resized();
}

void MixView::timerCallback()
{
    if (! isShowing()) return;
    for (auto* st : strips) st->tick();
    for (auto* st : groupStrips) st->tick();
    if (master) master->tick();
}

void MixView::openMastering (bool open)
{
    if (open && masterPage == nullptr)
    {
        masterPage = std::make_unique<MasterPage> (s);
        masterPage->onClose = [this] { MessageManager::callAsync ([sp = Component::SafePointer<MixView> (this)] { if (sp != nullptr) sp->openMastering (false); }); };
        addAndMakeVisible (*masterPage);
    }
    else if (! open) masterPage.reset();
    resized();
}

void MixView::resized()
{
    auto r = getLocalBounds();
    if (masterPage != nullptr) { masterPage->setBounds (r); masterPage->toFront (false); return; }
    const int w = stripW();
    if (master) master->setBounds (r.removeFromRight (compact ? 92 : 150));
    r.removeFromRight (4);
    viewport.setBounds (r);
    const int total = (strips.size() + vcaStrips.size()) * w + groupStrips.size() * (jmax (w, 104) + 6) + 16;
    const bool scroll = total > r.getWidth();
    content.setSize (jmax (r.getWidth(), total), r.getHeight() - (scroll ? 8 : 0));
    int x = 0;
    for (auto* st : order)
    {
        const bool grp = dynamic_cast<GroupStrip*> (st) != nullptr;
        const int sw = grp ? jmax (w, 104) : w;
        st->setBounds (x, 0, sw, content.getHeight());
        x += sw + (grp ? 6 : 0);
    }
    x += 8;
    for (auto* st : vcaStrips) { st->setBounds (x, 0, w, content.getHeight()); x += w; }
}

void MixView::paint (Graphics& g)
{
    g.fillAll (BG);
    auto free = getLocalBounds().toFloat().withTrimmedRight (compact ? 96.0f : 154.0f).withTrimmedLeft ((float) ((strips.size() + vcaStrips.size()) * stripW() + groupStrips.size() * (jmax (stripW(), 104) + 6) + 16));
    if (! compact && free.getWidth() > 200) makerTag (g, free.removeFromBottom (36).reduced (16, 8));
}
