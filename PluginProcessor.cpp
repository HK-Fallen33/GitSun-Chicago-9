#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    inline float triode (float x) noexcept
    {
        return x >= 0.0f ? std::tanh (x) : 1.15f * std::tanh (x / 1.15f);
    }

    inline float softRelu (float u) noexcept
    {
        return 0.5f * (u + std::sqrt (u * u + 0.0025f));
    }

    inline float powerStage (float x, float headroom) noexcept
    {
        const float u   = x / headroom;
        const float pos = std::tanh (softRelu (u));
        const float neg = std::tanh (softRelu (-u * 0.96f));
        return headroom * (pos - neg);
    }
}

Chicago9Processor::Chicago9Processor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    inputParam       = apvts.getRawParameterValue ("input");
    volumeParam      = apvts.getRawParameterValue ("volume");
    sagParam         = apvts.getRawParameterValue ("sag");
    masterParam      = apvts.getRawParameterValue ("master");
    cabParam         = apvts.getRawParameterValue ("cab");

    cabIRParam       = apvts.getRawParameterValue ("cabIR");
    tunerOnParam     = apvts.getRawParameterValue ("tunerOn");
    driveOnParam     = apvts.getRawParameterValue ("driveOn");
    driveGainParam   = apvts.getRawParameterValue ("driveGain");
    driveLevelParam  = apvts.getRawParameterValue ("driveLevel");
    vibeOnParam      = apvts.getRawParameterValue ("vibeOn");
    vibeRateParam    = apvts.getRawParameterValue ("vibeRate");
    vibeDepthParam   = apvts.getRawParameterValue ("vibeDepth");
    delayOnParam     = apvts.getRawParameterValue ("delayOn");
    delayTimeParam   = apvts.getRawParameterValue ("delayTime");
    delayRegenParam  = apvts.getRawParameterValue ("delayRegen");
    delayMixParam    = apvts.getRawParameterValue ("delayMix");
    reverbOnParam    = apvts.getRawParameterValue ("reverbOn");
    reverbMixParam   = apvts.getRawParameterValue ("reverbMix");
}

juce::AudioProcessorValueTreeState::ParameterLayout Chicago9Processor::createLayout()
{
    using PID = juce::ParameterID;
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        PID { "input", 1 }, "Input (dB)", juce::NormalisableRange<float> (-12.0f, 24.0f, 0.1f), 6.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        PID { "volume", 1 }, "Volume", juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f), 5.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        PID { "sag", 1 }, "Sag", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.5f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        PID { "master", 1 }, "Master (dB)", juce::NormalisableRange<float> (-30.0f, 6.0f, 0.1f), -6.0f));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        PID { "cab", 1 }, "Cab Sim", true));

    // IR principal : 1x8" Lap Steel (Champ Alnico) avec coupe sub + mordant studio
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        PID { "cabIR", 1 }, "Cabinet IR",
        juce::StringArray { "1x8\" Lap Steel (Champ)", "1x8\" Ceramic Low-Eff", "1x10\" Studio", "Custom WAV IR" },
        0));

    // Menu Effets & Tuner
    layout.add (std::make_unique<juce::AudioParameterBool>  (PID { "tunerOn", 1 }, "Tuner", false));
    layout.add (std::make_unique<juce::AudioParameterBool>  (PID { "driveOn", 1 }, "DOD 250", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> (PID { "driveGain", 1 }, "Drive Gain", 0.0f, 1.0f, 0.45f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (PID { "driveLevel", 1 }, "Drive Level", 0.0f, 1.0f, 0.65f));

    layout.add (std::make_unique<juce::AudioParameterBool>  (PID { "vibeOn", 1 }, "Univibe", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> (PID { "vibeRate", 1 }, "Vibe Rate", 0.2f, 8.0f, 1.7f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (PID { "vibeDepth", 1 }, "Vibe Depth", 0.0f, 1.0f, 0.65f));

    layout.add (std::make_unique<juce::AudioParameterBool>  (PID { "delayOn", 1 }, "Carbon Copy", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> (PID { "delayTime", 1 }, "Delay ms", 30.0f, 650.0f, 340.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (PID { "delayRegen", 1 }, "Delay Regen", 0.0f, 0.88f, 0.38f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (PID { "delayMix", 1 }, "Delay Mix", 0.0f, 1.0f, 0.28f));

    layout.add (std::make_unique<juce::AudioParameterBool>  (PID { "reverbOn", 1 }, "Spring Reverb", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> (PID { "reverbMix", 1 }, "Reverb Mix", 0.0f, 1.0f, 0.22f));

    return layout;
}

void Chicago9Processor::loadCustomImpulseResponse (const juce::File& wavFile)
{
    if (!wavFile.existsAsFile())
        return;

    irConvolution.loadImpulseResponse (wavFile,
                                       juce::dsp::Convolution::Stereo::yes,
                                       juce::dsp::Convolution::Trim::yes,
                                       0);
    customIRLoaded = true;
    customIRName = wavFile.getFileNameWithoutExtension();
}

void Chicago9Processor::updateCabinetFilters (int irChoice)
{
    lastCabIRChoice = irChoice;

    double hpFreq = 125.0, p1Freq = 160.0, p1Gain = 2.0, p2Freq = 2850.0, p2Gain = 5.5, lpFreq = 5100.0;

    if (irChoice == 1) // 1x8" Céramique peu efficient : encore plus sec et nasillard
    {
        hpFreq = 140.0; p1Freq = 220.0; p1Gain = 1.0; p2Freq = 3200.0; p2Gain = 6.5; lpFreq = 4600.0;
    }
    else if (irChoice == 2) // 1x10" Studio : un peu plus de corps
    {
        hpFreq = 95.0;  p1Freq = 135.0; p1Gain = 3.0; p2Freq = 2500.0; p2Gain = 4.0; lpFreq = 5600.0;
    }

    for (auto& c : ch)
    {
        c.spkHP.setHighPass (currentSampleRate, hpFreq, 0.7071);
        c.spkPeak1.setPeak (currentSampleRate, p1Freq, 1.1, p1Gain);
        c.spkPeak2.setPeak (currentSampleRate, p2Freq, 1.15, p2Gain);
        c.spkLP1.setLowPass (currentSampleRate, lpFreq, 0.5412);
        c.spkLP2.setLowPass (currentSampleRate, lpFreq, 1.3066);
    }
}

void Chicago9Processor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;

    oversampling.initProcessing ((size_t) samplesPerBlock);
    oversampling.reset();
    setLatencySamples ((int) std::ceil (oversampling.getLatencyInSamples()));

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, 2 };
    irConvolution.prepare (spec);
    springReverb.prepare (spec);
    springReverb.reset();

    delayBuffer.setSize (2, (int) (sampleRate * 1.2), false, true, true);
    delayWritePos = 0;

    tunerRing.assign ((size_t) (sampleRate * 0.12), 0.0f);
    tunerWritePos = 0;
    tunerSampleCounter = 0;
    vibePhase = 0.0f;

    const double fsOS = sampleRate * 4.0;
    lastCabIRChoice = -1;
    updateCabinetFilters ((int) cabIRParam->load());

    for (auto& c : ch)
    {
        c.reset();
        c.coupHP1.setHighPass (fsOS, 25.0, 0.7071);
        c.plateLP1.setLowPass (fsOS, 14000.0, 0.7071);
        c.coupHP2.setHighPass (fsOS, 10.0, 0.7071);
        c.plateLP2.setLowPass (fsOS, 12000.0, 0.7071);
        c.interHP.setHighPass (fsOS, 70.0, 0.7071);
        c.interLP.setLowPass (fsOS, 9000.0, 0.7071);
        c.outHP.setHighPass (fsOS, 55.0, 0.7071);
        c.outLP.setLowPass (fsOS, 7500.0, 0.7071);

        c.dodHP.setHighPass (sampleRate, 130.0, 0.7071);
        c.dodLP.setLowPass (sampleRate, 4600.0, 0.7071);
        c.delayLP.setLowPass (sampleRate, 2600.0, 0.7071);
    }

    sagAtk = (float) (1.0 - std::exp (-1.0 / (0.010 * fsOS)));
    sagRel = (float) (1.0 - std::exp (-1.0 / (0.150 * fsOS)));

    prevIn     = juce::Decibels::decibelsToGain (inputParam->load());
    const float v = volumeParam->load() / 10.0f;
    prevVol    = v * v;
    prevMaster = juce::Decibels::decibelsToGain (masterParam->load());
}

bool Chicago9Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void Chicago9Processor::updateTuner (const float* monoData, int numSamples)
{
    if (tunerRing.empty())
        return;

    const int ringSize = (int) tunerRing.size();
    for (int i = 0; i < numSamples; ++i)
    {
        tunerRing[(size_t) tunerWritePos] = monoData[i];
        tunerWritePos = (tunerWritePos + 1) % ringSize;
        ++tunerSampleCounter;
    }

    if (tunerSampleCounter < (int) (currentSampleRate * 0.06))
        return;
    tunerSampleCounter = 0;

    const int minLag = std::max (2, (int) (currentSampleRate / 1000.0));
    const int maxLag = std::min (ringSize / 2, (int) (currentSampleRate / 65.0));
    if (maxLag <= minLag)
        return;

    float bestCorr = 0.0f;
    int bestLag = -1;

    for (int lag = minLag; lag < maxLag; ++lag)
    {
        float sum = 0.0f;
        float e1 = 0.0f;
        float e2 = 0.0f;
        const int limit = ringSize - lag;

        for (int i = 0; i < limit; i += 2)
        {
            const int idx1 = (tunerWritePos + i) % ringSize;
            const int idx2 = (tunerWritePos + i + lag) % ringSize;
            const float a = tunerRing[(size_t) idx1];
            const float b = tunerRing[(size_t) idx2];
            sum += a * b;
            e1 += a * a;
            e2 += b * b;
        }

        const float denom = std::sqrt (e1 * e2) + 1.0e-9f;
        const float corr = sum / denom;
        if (corr > bestCorr)
        {
            bestCorr = corr;
            bestLag = lag;
        }
    }

    if (bestLag > 0 && bestCorr > 0.72f)
        detectedPitchHz.store ((float) (currentSampleRate / (double) bestLag), std::memory_order_relaxed);
    else
        detectedPitchHz.store (0.0f, std::memory_order_relaxed);
}

float Chicago9Processor::tubeChain (Channel& c, float x, float inGain, float volLin, float sag) noexcept
{
    float a = -triode (x * inGain * 6.0f);
    a = c.coupHP1.process (a);
    a = c.plateLP1.process (a);

    a *= volLin;

    float b = -triode (a * 8.0f);
    b = c.coupHP2.process (b);
    b = c.plateLP2.process (b);

    b = c.interHP.process (b);
    b = c.interLP.process (b);

    const float headroom = juce::jlimit (0.45f, 1.0f, 1.0f - 0.40f * sag * c.sagEnv);
    float p = powerStage (b, headroom);

    const float ap = std::abs (p);
    c.sagEnv += (ap - c.sagEnv) * (ap > c.sagEnv ? sagAtk : sagRel);

    p = c.outHP.process (p);
    p = c.outLP.process (p);
    return p;
}

void Chicago9Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2 || numSamples == 0)
        return;

    // Tuner en amont
    if (tunerOnParam->load() > 0.5f)
        updateTuner (buffer.getReadPointer (0), numSamples);

    // 1. DOD 250 Drive (pré-ampli)
    if (driveOnParam->load() > 0.5f)
    {
        const float driveGain  = 1.2f + driveGainParam->load() * 14.0f;
        const float driveLevel = driveLevelParam->load();

        for (int c = 0; c < 2; ++c)
        {
            float* d = buffer.getWritePointer (c);
            auto& f = ch[c];
            for (int i = 0; i < numSamples; ++i)
            {
                float s = f.dodHP.process (d[i]) * driveGain;
                s = s >= 0.0f ? std::tanh (s) : 1.18f * std::tanh (s / 1.18f);
                d[i] = f.dodLP.process (s) * driveLevel * 0.7f;
            }
        }
    }

    // 2. Univibe (4 all-pass + throb LFO)
    if (vibeOnParam->load() > 0.5f)
    {
        const float rate  = vibeRateParam->load();
        const float depth = vibeDepthParam->load();
        const float inc   = juce::MathConstants<float>::twoPi * rate / (float) currentSampleRate;

        for (int i = 0; i < numSamples; ++i)
        {
            float lfo = 0.5f * (1.0f + std::sin (vibePhase));
            lfo *= lfo;
            const double freq = 190.0 + (double) (lfo * depth * 1750.0f);
            vibePhase += inc;
            if (vibePhase >= juce::MathConstants<float>::twoPi)
                vibePhase -= juce::MathConstants<float>::twoPi;

            for (int c = 0; c < 2; ++c)
            {
                float* d = buffer.getWritePointer (c);
                const float dry = d[i];
                float wet = dry;
                for (auto& ap : ch[c].vibeAP)
                {
                    ap.setAllPass (currentSampleRate, freq, 0.7071);
                    wet = ap.process (wet);
                }
                d[i] = 0.5f * (dry + wet);
            }
        }
    }

    // 3. Chaîne tubes Gibson BR-9 (suréchantillonnée x4)
    const float inGain = juce::Decibels::decibelsToGain (inputParam->load());
    const float v      = volumeParam->load() / 10.0f;
    const float volLin = v * v;
    const float sag    = sagParam->load();
    const float master = juce::Decibels::decibelsToGain (masterParam->load());
    const bool  cabOn  = cabParam->load() > 0.5f;
    const int   irChoice = (int) cabIRParam->load();

    if (irChoice != lastCabIRChoice)
        updateCabinetFilters (irChoice);

    juce::dsp::AudioBlock<float> block (buffer);
    auto osBlock = oversampling.processSamplesUp (block);
    const size_t n = osBlock.getNumSamples();

    for (size_t c = 0; c < 2; ++c)
    {
        float* d = osBlock.getChannelPointer (c);
        for (size_t i = 0; i < n; ++i)
        {
            const float t = (float) i / (float) n;
            const float g = prevIn  + (inGain - prevIn)  * t;
            const float w = prevVol + (volLin - prevVol) * t;
            d[i] = tubeChain (ch[c], d[i], g, w, sag);
        }
    }

    oversampling.processSamplesDown (block);

    // 4. Simulation HP / IR
    if (cabOn)
    {
        if (irChoice == 3 && customIRLoaded)
        {
            juce::dsp::ProcessContextReplacing<float> ctx (block);
            irConvolution.process (ctx);
        }
        else
        {
            for (int c = 0; c < 2; ++c)
            {
                float* d = buffer.getWritePointer (c);
                auto& s = ch[c];
                for (int i = 0; i < numSamples; ++i)
                {
                    float y = s.spkHP.process (d[i]);
                    y = s.spkPeak1.process (y);
                    y = s.spkPeak2.process (y);
                    y = s.spkLP1.process (y);
                    y = s.spkLP2.process (y);
                    d[i] = y;
                }
            }
        }
    }

    // 5. Carbon Copy Delay
    if (delayOnParam->load() > 0.5f && delayBuffer.getNumSamples() > 1)
    {
        const int maxDelay = delayBuffer.getNumSamples() - 1;
        const int delaySamples = juce::jlimit (1, maxDelay,
            (int) (delayTimeParam->load() * 0.001f * (float) currentSampleRate));
        const float regen = delayRegenParam->load();
        const float mix   = delayMixParam->load();

        for (int i = 0; i < numSamples; ++i)
        {
            int readPos = delayWritePos - delaySamples;
            if (readPos < 0)
                readPos += delayBuffer.getNumSamples();

            for (int c = 0; c < 2; ++c)
            {
                float* d = buffer.getWritePointer (c);
                const float dry = d[i];
                const float delayed = delayBuffer.getSample (c, readPos);
                const float darkDelayed = ch[c].delayLP.process (delayed);

                delayBuffer.setSample (c, delayWritePos, juce::jlimit (-1.5f, 1.5f, dry + darkDelayed * regen));
                d[i] = dry + darkDelayed * mix;
            }
            delayWritePos = (delayWritePos + 1) % delayBuffer.getNumSamples();
        }
    }

    // 6. Spring Reverb
    if (reverbOnParam->load() > 0.5f)
    {
        const float mix = reverbMixParam->load();
        reverbParams.roomSize = 0.34f;
        reverbParams.damping  = 0.22f;
        reverbParams.wetLevel = mix;
        reverbParams.dryLevel = 1.0f - mix * 0.3f;
        reverbParams.width    = 0.35f;
        springReverb.setParameters (reverbParams);

        juce::dsp::ProcessContextReplacing<float> ctx (block);
        springReverb.process (ctx);
    }

    buffer.applyGainRamp (0, numSamples, prevMaster, master);

    for (int c = 0; c < 2; ++c)
    {
        float* d = buffer.getWritePointer (c);
        for (int i = 0; i < numSamples; ++i)
            d[i] = juce::jlimit (-1.0f, 1.0f, d[i]);
    }

    prevIn = inGain;
    prevVol = volLin;
    prevMaster = master;
}

juce::AudioProcessorEditor* Chicago9Processor::createEditor()
{
    return new Chicago9Editor (*this);
}

void Chicago9Processor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("customIRName", customIRName, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void Chicago9Processor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto state = juce::ValueTree::fromXml (*xml);
            customIRName = state.getProperty ("customIRName", "").toString();
            apvts.replaceState (state);
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Chicago9Processor();
}
