/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
#include "Views.h"

TopBar::TopBar (Session& se) : s (se)
{
    for (auto* b : { &play, &stop, &rec, &loop, &beat, &track, &mix, &bug, &mode, &plugins, &fileNew, &open, &save, &audio })
        addAndMakeVisible (b);

    play.icon = CapButton::play; play.text = {};
    stop.icon = CapButton::stop; stop.text = {};
    rec.icon = CapButton::rec; rec.text = {};
    loop.icon = CapButton::loop; loop.text = {};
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
    bug.icon = CapButton::bug;
    bug.light = theme::REC;
    bug.onClick = [this] { if (onBug) onBug(); };
    bug.setTooltip ("Report a bug or an idea: goes straight to our Discord, no login");
    mode.isOn = [this] { return s.pro(); };
    mode.onClick = [this] { if (onMode) onMode(); };
    mode.setTooltip ("PRO shows everything; off: BEGINNER, as simple as it gets");
    plugins.onClick = [this] { if (onPlugins) onPlugins(); };
    fileNew.onClick = [this] { if (onNew) onNew(); };
    open.onClick    = [this] { if (onOpen) onOpen(); };
    save.onClick    = [this] { if (onSave) onSave(); };
    audio.onClick   = [this] { if (onSettings) onSettings(); };

    play.setTooltip ("Play / pause (Space)");
    stop.setTooltip ("Stop; press again to go back to the start");
    rec.setTooltip ("Record onto the armed tracks (R)");
    beat.setTooltip ("BEAT: channel rack and playlist (F1)");
    track.setTooltip ("TRACK: arrangement and key editor (F2)");
    mix.setTooltip ("MIX: the mixer (F3)");
    plugins.setTooltip ("Find plugins: SWTD plugins are listed first everywhere");
    startTimerHz (30);
}

void TopBar::resized()
{
    auto r = getLocalBounds().reduced (10, 9);
    r.removeFromLeft (170);                                   /* the name plate */
    const int bw = 66, gap = 6;
    for (auto* b : { &play, &stop, &rec, &loop }) { b->setBounds (r.removeFromLeft (bw)); r.removeFromLeft (gap); }
    r.removeFromLeft (10);
    display = r.removeFromLeft (300).toFloat();
    posArea = display.withWidth (180);
    bpmArea = display.withTrimmedLeft (180);
    r.removeFromLeft (18);
    for (auto* b : { &beat, &track, &mix }) { b->setBounds (r.removeFromLeft (bw + 8)); r.removeFromLeft (gap); }
    for (auto* b : { &audio, &save, &open, &fileNew, &plugins, &mode, &bug })
    {
        if (! b->isVisible()) continue;
        b->setBounds (r.removeFromRight (b == &plugins ? 84 : b == &bug ? 48 : 62)); r.removeFromRight (b == &mode ? gap * 3 : gap);
    }
}

void TopBar::paint (Graphics& g)
{
    theme::coat (g, getLocalBounds(), getTopLevelComponent()->getLocalBounds(), 7);
    theme::dawnLine (g, getLocalBounds().removeFromBottom (2).toFloat());

    /* the name plate: the rising sun and the name */
    auto plate = getLocalBounds().reduced (14, 10).removeFromLeft (165).toFloat();
    theme::sun (g, plate.removeFromLeft (34).withSizeKeepingCentre (34, 28).translated (0, -4));
    plate.removeFromLeft (8);
    g.setColour (theme::TEXT);
    g.setFont (theme::mono (30.0f));
    g.drawText ("D4WN", plate.removeFromTop (plate.getHeight() * 0.7f), Justification::bottomLeft);
    theme::print (g, "SWTDR34MZ", plate, Justification::topLeft, 10.0f, theme::DIM);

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
    for (auto* b : { &loop, &plugins, &audio }) b->setVisible (pro);
    resized();
    repaint();
}
