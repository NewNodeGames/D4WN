/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
#include "Views.h"

TopBar::TopBar (Session& se) : s (se)
{
    for (auto* b : { &play, &stop, &rec, &loop, &rewind, &beat, &live, &track, &mix, &rig, &bug, &chordsBtn, &mode, &fileMenu, &setupMenu })
        addAndMakeVisible (b);

    play.icon = CapButton::play; play.text = {};
    stop.icon = CapButton::stop; stop.text = {};
    rec.icon = CapButton::rec; rec.text = {};
    loop.icon = CapButton::loop; loop.text = {};
    rewind.icon = CapButton::rewind;
    rewind.light = theme::WARN;
    rewind.onClick = [this] { toast = s.catchLastMinutes(); toastUntil = Time::getMillisecondCounter() + 4000; };
    rewind.setTooltip ("R3W1ND: D4WN keeps the last 2 minutes of every input. Played something good without REC? Click to catch it as clips.");
    play.isOn = [this] { return s.edit->getTransport().isPlaying(); };
    play.onClick = [this] { s.togglePlay(); };
    stop.onClick = [this] { s.stop(); };
    rec.light = theme::REC;
    rec.isOn = [this] { return s.edit->getTransport().isRecording(); };
    rec.onClick = [this] { s.toggleRecord(); };
    loop.isOn = [this] { return s.edit->getTransport().looping.get(); };
    loop.onClick = [this] { auto& t = s.edit->getTransport(); t.looping = ! t.looping.get(); };

    beat.isOn  = [this] { return view == 0; };  beat.onClick  = [this] { if (onView) onView (0); };
    track.isOn = [this] { return view == 1; };  track.onClick = [this] { if (onView) onView (1); };
    mix.isOn   = [this] { return view == 2; };  mix.onClick   = [this] { if (onView) onView (2); };
    live.isOn  = [this] { return view == 4; };  live.onClick  = [this] { if (onView) onView (4); };
    live.setTooltip ("LIVE: launch clips and scenes, Ableton style (F5)");
    rig.isOn   = [this] { return view == 3; };  rig.onClick   = [this] { if (onView) onView (3); };
    rig.setTooltip ("RIG: your hardware synths and drum machines, DAWless (F4)");
    chordsBtn.isOn = [this] { return chordsShown && chordsShown(); };
    chordsBtn.onClick = [this] { if (onChords) onChords(); repaint(); };
    chordsBtn.setTooltip ("CHORD MODE: one finger plays a chord, the melody always fits (F6)");
    bug.icon = CapButton::bug;
    bug.light = theme::REC;
    bug.onClick = [this] { if (onBug) onBug(); };
    bug.setTooltip ("Report a bug or an idea: goes straight to the SWTD Discord, no login");
    mode.isOn = [this] { return s.pro(); };
    mode.onClick = [this] { if (onMode) onMode(); };
    mode.setTooltip ("PRO shows everything; off: BEGINNER, as simple as it gets");
    fileMenu.onClick = [this] {
        PopupMenu m;
        m.addItem ("New song", [this] { if (onNew) onNew(); });
        m.addItem ("Open ...", [this] { if (onOpen) onOpen(); });
        m.addItem ("Save  (Ctrl+S)", [this] { if (onSave) onSave(); });
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (fileMenu));
    };
    setupMenu.onClick = [this] {
        PopupMenu m;
        m.addItem ("Audio and MIDI ...", [this] { if (onSettings) onSettings(); });
        m.addItem ("Find plugins ...", [this] { if (onPlugins) onPlugins(); });
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (setupMenu));
    };

    play.setTooltip ("Play / pause (Space)");
    stop.setTooltip ("Stop; press again to go back to the start");
    rec.setTooltip ("Record onto the armed tracks (R)");
    beat.setTooltip ("BEAT: channel rack and playlist (F1)");
    track.setTooltip ("TRACK: arrangement and key editor (F2)");
    mix.setTooltip ("MIX: the mixer (F3)");
    setupMenu.setTooltip ("Audio/MIDI devices and the plugin scanner (SWTD plugins are listed first everywhere)");
    startTimerHz (30);
}

/* grouped by job, left to right: who we are, the transport (one joined group), where we are (display),
   the workspaces (one segmented control, centred), and the things you need now and then on the right */
void TopBar::resized()
{
    auto r = getLocalBounds().reduced (10, 9);
    compactLogo = getWidth() < 1350;
    r.removeFromLeft (compactLogo ? 52 : 160);
    r.removeFromLeft (8);
    const int tw = getWidth() < 1300 ? 42 : 50;
    for (auto* b : { &play, &stop, &rec, &loop, &rewind })
    {
        if (! b->isVisible()) continue;
        b->setBounds (r.removeFromLeft (tw));
        r.removeFromLeft (2);
    }
    r.removeFromLeft (10);
    display = r.removeFromLeft (getWidth() < 1300 ? 200 : 250).toFloat();
    posArea = display.withWidth (display.getWidth() * 0.6f);
    bpmArea = display.withTrimmedLeft (display.getWidth() * 0.6f);
    r.removeFromLeft (12);

    for (auto* b : { &setupMenu, &fileMenu, &mode, &chordsBtn, &bug })
    {
        if (! b->isVisible()) continue;
        b->setBounds (r.removeFromRight (b == &bug ? 44 : (b == &chordsBtn ? 84 : 66)));
        r.removeFromRight (b == &mode ? 14 : 4);
    }
    r.removeFromRight (8);

    Array<CapButton*> tabs;
    for (auto* b : { &beat, &live, &track, &mix, &rig }) if (b->isVisible()) tabs.add (b);
    const int vw = jmin (82, (r.getWidth() - (tabs.size() - 1) * 2) / jmax (1, tabs.size()));
    auto group = r.withSizeKeepingCentre (tabs.size() * vw + (tabs.size() - 1) * 2, r.getHeight());
    for (auto* b : tabs) { b->setBounds (group.removeFromLeft (vw)); group.removeFromLeft (2); }
}

void TopBar::paint (Graphics& g)
{
    theme::coat (g, getLocalBounds(), getTopLevelComponent()->getLocalBounds(), 7);
    theme::dawnLine (g, getLocalBounds().removeFromBottom (2).toFloat());

    /* the name plate: the mark and the wordmark, white, nothing else */
    auto plate = getLocalBounds().reduced (14, 12).removeFromLeft (165).toFloat();
    theme::sun (g, plate.removeFromLeft (46));
    plate.removeFromLeft (10);
    g.setColour (theme::TEXT);
    auto f = theme::mono (31.0f);
    f.setExtraKerningFactor (0.16f);
    if (! compactLogo) { g.setFont (f); g.drawText ("D4WN", plate, Justification::centredLeft); }

    /* the display behind glass: position and tempo */
    theme::well (g, display.expanded (3));
    g.setColour (Colour (0xff050708));
    g.fillRoundedRectangle (display, 3);
    const double beats = s.beatsNow();
    const int bar = (int) std::floor (beats / 4) + 1, bt = (int) std::floor (std::fmod (beats, 4.0)) + 1;
    const int tick = (int) std::floor (std::fmod (beats, 1.0) * 100);
    theme::glowText (g, String (bar).paddedLeft ('0', 3) + "." + String (bt) + "." + String (tick).paddedLeft ('0', 2),
                     posArea.reduced (12, 4), Justification::centredLeft, 26.0f);
    theme::glowText (g, String (s.bpm(), 1), bpmArea.reduced (10, 4).withTrimmedBottom (10), Justification::centredRight, 24.0f);
    g.setColour (theme::GLOW.withAlpha (0.55f));
    g.setFont (theme::font (10.0f));
    g.drawText ("BPM", bpmArea.reduced (10, 3).removeFromBottom (12), Justification::centredRight);
    g.drawText ("BAR . BEAT . TICK", posArea.reduced (12, 3).removeFromBottom (12), Justification::centredLeft);
    if (toastUntil != 0)
    {
        g.setColour (Colour (0xf0050708));
        g.fillRect (display.reduced (2));
        theme::print (g, toast, display.reduced (12, 4), Justification::centredLeft, 12.5f, theme::WARN, 2);
    }
    theme::glass (g, display);
}

void TopBar::mouseDown (const MouseEvent& e)
{
    dragBpm = s.bpm();
    if (posArea.contains (e.position)) s.edit->getTransport().setPosition (0s);
}

void TopBar::mouseDrag (const MouseEvent& e)
{
    if (bpmArea.contains (e.mouseDownPosition))
        s.setBpm (std::round ((dragBpm - e.getDistanceFromDragStartY() * (e.mods.isShiftDown() ? 0.05 : 0.5)) * 10) / 10);
}

void TopBar::mouseDoubleClick (const MouseEvent& e)
{
    if (! bpmArea.contains (e.position)) return;
    auto* w = new AlertWindow ("Tempo", "BPM", MessageBoxIconType::NoIcon);
    w->addTextEditor ("bpm", String (s.bpm(), 1));
    w->addButton ("OK", 1, KeyPress (KeyPress::returnKey));
    w->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));
    w->enterModalState (true, ModalCallbackFunction::create ([this, w] (int r) {
        if (r == 1) s.setBpm (w->getTextEditorContents ("bpm").getDoubleValue());
    }), true);
}

/* BEGINNER: only what a first song needs */
void TopBar::applyMode()
{
    const bool pro = s.pro();
    for (auto* b : { &loop, &setupMenu }) b->setVisible (pro);
    beat.setVisible (s.shows (Session::beats));
    rig.setVisible (false);   /* RIG (DAWless) comes back later; its code stays */
    live.setVisible (pro);
    resized();
    repaint();
}
