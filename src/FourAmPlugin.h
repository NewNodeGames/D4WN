/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
/* 4AM, D4WN's own synth (FourAmDsp.h), as an engine plugin: 32 knobs in four pages of eight (SOUND, TONE, ENVELOPES,
 * FX), every one automatable and saved in the song. Pitch bend +-2. */
#pragma once
#include "Common.h"
#include "FourAmDsp.h"

class FourAmPlugin : public te::Plugin
{
public:
    explicit FourAmPlugin (te::PluginCreationInfo info) : te::Plugin (info)
    {
        auto* um = getUndoManager();
        for (int p = 0; p < fouram::NPAR; ++p)
        {
            const auto& in = fouram::info (p);
            values[p].referTo (state, in.id, um, in.def);
            NormalisableRange<float> range (in.lo, in.hi, in.choices > 0 ? 1.0f : 0.0f);
            params[p] = addParam (in.id, in.name, range,
                                  [p] (float v) { return text (p, v); }, [] (const String& s) { return s.getFloatValue(); });
            params[p]->attachToCurrentValue (values[p]);
        }
    }
    ~FourAmPlugin() override
    {
        notifyListenersOfDeletion();
        for (auto& p : params) if (p != nullptr) p->detachFromCurrentValue();
    }
    static const char* getPluginName() { return "4AM"; }
    static inline const char* xmlTypeName = "d4wn4am";
    String getName() const override { return "4AM"; }
    String getPluginType() override { return xmlTypeName; }
    String getShortName (int) override { return "4AM"; }
    String getSelectableDescription() override { return "4AM synth"; }
    bool isSynth() override { return true; }
    bool takesMidiInput() override { return true; }
    bool takesAudioInput() override { return false; }
    bool producesAudioWhenNoAudioInput() override { return true; }
    int getNumOutputChannelsGivenInputs (int) override { return 2; }
    te::Plugin::BusLayout getBusses() const override { return te::Plugin::BusLayout::singleStereoInOut(); }
    void initialise (const te::PluginInitialisationInfo& info) override { const ScopedLock sl (lock); engine.prepare (info.sampleRate); sr = info.sampleRate; }
    void deinitialise() override {}
    void reset() override { const ScopedLock sl (lock); engine.allOff(); }
    void restorePluginStateFromValueTree (const ValueTree& v) override
    {
        te::copyValueTree (state, v, nullptr);
        for (auto* p : getAutomatableParameters()) p->updateFromAttachedValue();
    }

    static String text (int p, float v)
    {
        const auto& in = fouram::info (p);
        if (in.choices > 0) return fouram::choiceName (p, roundToInt (v));
        if (p == fouram::BTUNE) return (v > 0 ? "+" : "") + String (roundToInt (v)) + " st";
        if (in.lo < 0) return (v > 0 ? "+" : "") + String (roundToInt (v * 100)) + "%";
        return String (roundToInt (v * 100)) + "%";
    }

    void applyToBuffer (const te::PluginRenderContext& fc) override
    {
        if (fc.destBuffer == nullptr || fc.bufferNumSamples <= 0) return;
        te::clearChannels (*fc.destBuffer, 0, -1, fc.bufferStartSample, fc.bufferNumSamples);
        const ScopedLock sl (lock);
        for (int p = 0; p < fouram::NPAR; ++p) engine.par[p] = params[p]->getCurrentValue();
        engine.bpm = (float) edit.tempoSequence.getTempos()[0]->getBpm();
        const int n = fc.bufferNumSamples;
        float* L = fc.destBuffer->getWritePointer (0, fc.bufferStartSample);
        float* R = fc.destBuffer->getWritePointer (jmin (1, fc.destBuffer->getNumChannels() - 1), fc.bufferStartSample);
        int pos = 0;
        if (fc.bufferForMidiMessages != nullptr)
        {
            if (fc.bufferForMidiMessages->isAllNotesOff) engine.allOff();
            for (auto& m : *fc.bufferForMidiMessages)
            {
                const int at = jlimit (0, n, roundToInt (m.getTimeStamp() * sr));
                if (at > pos) { engine.process (L + pos, R + pos, at - pos); pos = at; }
                if (m.isNoteOn()) engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
                else if (m.isNoteOff()) engine.noteOff (m.getNoteNumber());
                else if (m.isPitchWheel()) engine.bend ((float) (m.getPitchWheelValue() - 8192) / 8192.0f * 2.0f);
                else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allOff();
            }
        }
        if (pos < n) engine.process (L + pos, R + pos, n - pos);
    }

    te::AutomatableParameter::Ptr params[fouram::NPAR];
private:
    CachedValue<float> values[fouram::NPAR];
    fouram::Engine engine;
    CriticalSection lock;
    double sr = 48000;
};
