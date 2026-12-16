#pragma once
/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
#include "../Common.h"

/* The figure in the inspector's empty space: a hologram, barely there. It breathes, sways a hair,
   scanlines run down it and now and then the projection glitches. Never takes a click. */
class Hologram : public Component, private Timer
{
public:
    Hologram();
    void paint (Graphics&) override;
    void visibilityChanged() override { update(); }
    void parentHierarchyChanged() override { update(); }
    void resized() override { update(); }
    static bool enabled();
    static void setEnabled (bool);
private:
    void update();
    void timerCallback() override;
    Image img, glow;
    double t0 = Time::getMillisecondCounterHiRes();
    double glitchAt = 0, glitchUntil = 0;
    float glitchY = 0, glitchH = 0, glitchDx = 0;
    Random rnd;
};
