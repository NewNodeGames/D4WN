/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
/* A VCA's hand on a track: a hidden gain in the track's chain that follows its VCA fader (Cubase VCA). The track's
 * own fader stays where it is; the VCA moves every member together, relative. Changes glide, no clicks. */
#pragma once
#include "Common.h"

class VcaGainPlugin : public te::Plugin
{
public:
    explicit VcaGainPlugin (te::PluginCreationInfo info) : te::Plugin (info) {}
    ~VcaGainPlugin() override { notifyListenersOfDeletion(); }

    static const char* getPluginName() { return "D4WN VCA"; }
    static inline const char* xmlTypeName = "d4wnVca";
    String getName() const override { return "VCA"; }
    String getPluginType() override { return xmlTypeName; }
    String getShortName (int) override { return "VCA"; }
    String getSelectableDescription() override { return "D4WN VCA gain"; }
    int getNumOutputChannelsGivenInputs (int n) override { return jmin (n, 2); }
    te::Plugin::BusLayout getBusses() const override { return te::Plugin::BusLayout::singleStereoInOut(); }

    void initialise (const te::PluginInitialisationInfo&) override { cur = target(); }
    void deinitialise() override {}
    void reset() override {}

    std::atomic<float> db { 0.0f };
    float target() const { return db.load() <= -95.0f ? 0.0f : Decibels::decibelsToGain (db.load()); }

    void applyToBuffer (const te::PluginRenderContext& fc) override
    {
        if (fc.destBuffer == nullptr) return;
        const float to = target();
        if (std::abs (to - cur) < 1.0e-6f && std::abs (to - 1.0f) < 1.0e-6f) return;
        const int n = fc.bufferNumSamples;
        for (int c = 0; c < jmin (2, fc.destBuffer->getNumChannels()); ++c)
            fc.destBuffer->applyGainRamp (c, fc.bufferStartSample, n, cur, to);
        cur = to;
    }

private:
    float cur = 1.0f;
};
