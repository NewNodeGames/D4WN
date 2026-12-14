/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
/* REFERENCE in mastering: a finished song you like, switched in place of your mix (A/B) at the same loudness, so
 * you hear the difference and not just "louder is better". It plays in time with the song position. */
#pragma once
#include "Common.h"

class ReferencePlugin : public te::Plugin
{
public:
    explicit ReferencePlugin (te::PluginCreationInfo info) : te::Plugin (info) {}
    ~ReferencePlugin() override { notifyListenersOfDeletion(); }
    static const char* getPluginName() { return "D4WN Reference"; }
    static inline const char* xmlTypeName = "d4wnReference";
    String getName() const override { return "REFERENCE"; }
    String getPluginType() override { return xmlTypeName; }
    String getShortName (int) override { return "REF"; }
    String getSelectableDescription() override { return "D4WN reference A/B"; }
    int getNumOutputChannelsGivenInputs (int n) override { return jmin (n, 2); }
    te::Plugin::BusLayout getBusses() const override { return te::Plugin::BusLayout::singleStereoInOut(); }
    void initialise (const te::PluginInitialisationInfo& info) override { sr = info.sampleRate; }
    void deinitialise() override {}
    void reset() override {}

    /* message thread: load a file (decoded whole, kept as stereo) */
    bool load (const File& f)
    {
        AudioFormatManager fm;
        fm.registerBasicFormats();
        std::unique_ptr<AudioFormatReader> r (fm.createReaderFor (f));
        if (r == nullptr || r->lengthInSamples <= 0) return false;
        auto buf = std::make_shared<AudioBuffer<float>> (2, (int) std::min<long long> ((long long) r->lengthInSamples, (long long) (r->sampleRate * 600)));
        r->read (buf.get(), 0, buf->getNumSamples(), 0, true, true);
        double sum = 0;
        for (int c = 0; c < 2; ++c) { auto* d = buf->getReadPointer (c); for (int i = 0; i < buf->getNumSamples(); ++i) sum += d[i] * d[i]; }
        refRms = (float) std::sqrt (sum / jmax (1.0, 2.0 * buf->getNumSamples()));
        fileRate = r->sampleRate;
        std::atomic_store (&audio, std::shared_ptr<const AudioBuffer<float>> (buf));
        name = f.getFileNameWithoutExtension();
        return true;
    }

    std::atomic<bool> listenRef { false };   /* B: the reference instead of the mix */
    String name;
    bool loaded() const { return std::atomic_load (&audio) != nullptr; }

    void applyToBuffer (const te::PluginRenderContext& fc) override
    {
        if (fc.destBuffer == nullptr || fc.isRendering) return;   /* never in an export */
        auto& b = *fc.destBuffer;
        const int n = fc.bufferNumSamples, nch = jmin (2, b.getNumChannels());
        /* the mix's loudness, slowly (about 3 s), for the match */
        if (! listenRef.load())
        {
            double s = 0;
            for (int c = 0; c < nch; ++c) { auto* d = b.getReadPointer (c, fc.bufferStartSample); for (int i = 0; i < n; ++i) s += d[i] * d[i]; }
            const float blockRms = (float) std::sqrt (s / jmax (1, n * nch));
            const float a = std::exp (-(float) n / (float) (3.0 * sr));
            if (blockRms > 1.0e-4f) mixRms = mixRms * a + blockRms * (1 - a);
            return;
        }
        auto buf = std::atomic_load (&audio);
        if (buf == nullptr) return;
        const double ratio = fileRate / sr;
        const double startSec = fc.editTime.getStart().inSeconds();
        const int len = buf->getNumSamples();
        const float gain = refRms > 1.0e-5f ? jlimit (0.05f, 4.0f, mixRms / refRms) : 1.0f;
        for (int i = 0; i < n; ++i)
        {
            double pos = std::fmod ((startSec + i / sr) * fileRate, (double) len);
            if (pos < 0) pos += len;
            const int p0 = (int) pos, p1 = (p0 + 1) % len;
            const float f = (float) (pos - p0);
            for (int c = 0; c < nch; ++c)
            {
                auto* src = buf->getReadPointer (c);
                b.getWritePointer (c, fc.bufferStartSample)[i] = (src[p0] * (1 - f) + src[p1] * f) * gain;
            }
        }
        ignoreUnused (ratio);
    }

private:
    double sr = 44100, fileRate = 44100;
    float refRms = 0, mixRms = 0.1f;
    std::shared_ptr<const AudioBuffer<float>> audio;
};
