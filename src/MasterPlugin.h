/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
/* D4WN MASTER as a plugin on the master bus (see MasterDsp.h). Its settings live in the song. */
#pragma once
#include "Common.h"
#include "MasterDsp.h"

class MasterPlugin : public te::Plugin
{
public:
    explicit MasterPlugin (te::PluginCreationInfo info) : te::Plugin (info) { load(); }
    ~MasterPlugin() override { notifyListenersOfDeletion(); }

    static const char* getPluginName() { return "D4WN Master"; }
    static inline const char* xmlTypeName = "d4wnMaster";
    String getName() const override { return "D4WN MASTER"; }
    String getPluginType() override { return xmlTypeName; }
    String getShortName (int) override { return "MASTER"; }
    String getSelectableDescription() override { return "D4WN mastering chain"; }
    int getNumOutputChannelsGivenInputs (int n) override { return jmin (n, 2); }
    te::Plugin::BusLayout getBusses() const override { return te::Plugin::BusLayout::singleStereoInOut(); }
    double getLatencySeconds() override { return 0.002; }

    void initialise (const te::PluginInitialisationInfo& info) override { dsp.prepare (info.sampleRate); }
    void deinitialise() override {}
    void reset() override { dsp.reset(); }
    void restorePluginStateFromValueTree (const ValueTree& v) override { te::copyValueTree (state, v, nullptr); load(); }

    void applyToBuffer (const te::PluginRenderContext& fc) override
    {
        if (fc.destBuffer == nullptr || fc.destBuffer->getNumChannels() < 2) return;
        float* ch[2] = { fc.destBuffer->getWritePointer (0, fc.bufferStartSample), fc.destBuffer->getWritePointer (1, fc.bufferStartSample) };
        /* an export may go up to -1 dBFS; listening stays under the ear protection at -3 dBFS */
        params.ceilingDb = fc.isRendering ? -1.0f : -3.2f;
        dsp.process (ch, 2, fc.bufferNumSamples, params, meters, &listen);
    }

    /* the knobs: name -> value, kept in the song */
    enum Knob { lowEnd, air, dynamics, glue, exciter, width, drive, ceiling, numKnobs };
    static const char* knobName (int k) { static const char* n[] = { "lowEnd", "air", "dynamics", "glue", "exciter", "width", "drive", "ceiling" }; return n[k]; }
    std::atomic<float>& knob (int k)
    {
        std::atomic<float>* a[] = { &params.lowEnd, &params.air, &params.dynamics, &params.glue, &params.exciter, &params.width, &params.drive, &params.ceilingDb };
        return *a[k];
    }
    void set (int k, float v) { knob (k) = v; state.setProperty (knobName (k), v, getUndoManager()); }
    bool isOn (int module) const { return params.on[module]; }
    void setOn (int module, bool o) { params.on[module] = o; state.setProperty ("on" + String (module), o, getUndoManager()); }

    /* one-click characters */
    void preset (int which)
    {
        struct P { float lo, air, dyn, glue, exc, width, drive; };
        static const P ps[] = { { 2.0f, 1.5f, 0.35f, 0.40f, 0.25f, 1.15f, 6.0f },     /* CLUB */
                                { 3.0f, 1.0f, 0.30f, 0.45f, 0.15f, 1.05f, 6.0f },     /* HIP HOP */
                                { 1.0f, 2.0f, 0.35f, 0.35f, 0.30f, 1.20f, 5.0f },     /* POP */
                                { 1.5f, -1.0f, 0.25f, 0.50f, 0.10f, 1.00f, 3.0f },    /* WARM */
                                { 0.5f, 0.5f, 0.20f, 0.25f, 0.10f, 1.10f, 2.0f } };   /* OPEN */
        const auto& p = ps[jlimit (0, 4, which)];
        set (lowEnd, p.lo); set (air, p.air); set (dynamics, p.dyn); set (glue, p.glue); set (exciter, p.exc); set (width, p.width); set (drive, p.drive);
        for (int m = 0; m < 6; ++m) setOn (m, true);
    }

    MasterParams params;
    MasterMeters meters;
    MasterListen listen;

    /* the assistant: listen to the mix for a while, then set everything */
    void startListening() { listen.active = false; listen.clear(); listen.active = true; }
    bool isListening() const { return listen.active; }
    MasterSuggestion finishListening (int genre, float targetLufs)
    {
        listen.active = false;
        auto sug = suggestMaster (listen, genre, targetLufs);
        set (lowEnd, sug.lowEnd); set (air, sug.air); set (dynamics, sug.dynamics); set (glue, sug.glue);
        set (exciter, sug.exciter); set (width, sug.width); set (drive, sug.drive);
        for (int m = 0; m < 6; ++m) setOn (m, true);
        return sug;
    }

private:
    MasterDsp dsp;
    void load()
    {
        for (int k = 0; k < numKnobs; ++k)
            if (state.hasProperty (knobName (k))) knob (k) = (float) state[knobName (k)];
        for (int m = 0; m < 6; ++m)
            if (state.hasProperty ("on" + String (m))) params.on[m] = (bool) state["on" + String (m)];
    }
};
