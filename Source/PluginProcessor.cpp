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
    bypassParam      = apvts.getRawParameterValue ("bypass");
    inputParam       = apvts.getRawParameterValue ("input");
    gateParam        = apvts.getRawParameterValue ("gate");
    toneParam        = apvts.getRawParameterValue ("tone");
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

    micSimOnParam    = apvts.getRawParameterValue ("micSimOn");
    micAModelParam   = apvts.getRawParameterValue ("micAModel");
    micAPosParam     = apvts.getRawParameterValue ("micAPos");
    micADistParam    = apvts.getRawParameterValue ("micADist");
    micALevelParam   = apvts.getRawParameterValue ("micALevel");
    micAPanParam     = apvts.getRawParameterValue ("micAPan");
    micAPhaseParam   = apvts.getRawParameterValue ("micAPhase");
    micAOnParam      = apvts.getRawParameterValue ("micAOn");

    micBModelParam   = apvts.getRawParameterValue ("micBModel");
    micBPosParam     = apvts.getRawParameterValue ("micBPos");
    micBDistParam    = apvts.getRawParameterValue ("micBDist");
    micBLevelParam   = apvts.getRawParameterValue ("micBLevel");
    micBPanParam     = apvts.getRawParameterValue ("micBPan");
    micBPhaseParam   = apvts.getRawParameterValue ("micBPhase");
    micBOnParam      = apvts.getRawParameterValue ("micBOn");
}

juce::AudioProcessorValueTreeState::ParameterLayout Chicago9Processor::createLayout()
{
    using PID = juce::ParameterID;
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<juce::AudioParameterBool> (
        PID { "bypass", 1 }, "Bypass", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        PID { "input", 1 }, "Input (dB)", juce::NormalisableRange<float> (-12.0f, 24.0f, 0.1f), 6.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        PID { "gate", 1 }, "Gate (dB)", juce::NormalisableRange<float> (-80.0f, -20.0f, 0.5f), -72.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        PID { "tone", 1 }, "Tone", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.72f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        PID { "volume", 1 }, "Volume", juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f), 5.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        PID { "sag", 1 }, "Sag", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.5f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        PID { "master", 1 }, "Master (dB)", juce::NormalisableRange<float> (-30.0f, 6.0f, 0.1f), -6.0f));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        PID { "cab", 1 }, "Cab Sim", true));

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        PID { "cabIR", 1 }, "Cabinet IR",
        juce::StringArray { "1x8\" Lap Steel (Champ)", "1x8\" Ceramic Low-Eff", "1x10\" Studio", "Custom WAV IR" },
        0));

    layout.add (std::make_unique<juce::AudioParameterBool>  (PID { "tunerOn", 1 }, "Tuner", false));
    layout.add (std::make_unique<juce::AudioParameterBool>  (PID { "driveOn", 1 }, "Drive", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> (PID { "driveGain", 1 }, "Drive Gain", 0.0f, 1.0f, 0.45f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (PID { "driveLevel", 1 }, "Drive Level", 0.0f, 1.0f, 0.65f));

    layout.add (std::make_unique<juce::AudioParameterBool>  (PID { "vibeOn", 1 }, "Vibe", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> (PID { "vibeRate", 1 }, "Vibe Rate", 0.2f, 8.0f, 1.7f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (PID { "vibeDepth", 1 }, "Vibe Depth", 0.0f, 1.0f, 0.65f));

    layout.add (std::make_unique<juce::AudioParameterBool>  (PID { "delayOn", 1 }, "Delay", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> (PID { "delayTime", 1 }, "Delay Time", 30.0f, 650.0f, 340.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (PID { "delayRegen", 1 }, "Delay Regen", 0.0f, 0.88f, 0.38f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (PID { "delayMix", 1 }, "Delay Mix", 0.0f, 1.0f, 0.28f));

    layout.add (std::make_unique<juce::AudioParameterBool>  (PID { "reverbOn", 1 }, "Reverb", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> (PID { "reverbMix", 1 }, "Reverb Mix", 0.0f, 1.0f, 0.22f));

    juce::StringArray micModels {
        "Dynamic 57",
        "Ribbon 44 (RCA)",
        "Ribbon 77-DX",
        "Dynamic 55 (Unidyne)",
        "Condenser 47"
    };

    layout.add (std::make_unique<juce::AudioParameterBool>   (PID { "micSimOn", 1 }, "Mic Sim", true));

    layout.add (std::make_unique<juce::AudioParameterChoice> (PID { "micAModel", 1 }, "Mic A Model", micModels, 0));
    layout.add (std::make_unique<juce::AudioParameterFloat>  (PID { "micAPos", 1 }, "Mic A Position", 0.0f, 1.0f, 0.30f));
    layout.add (std::make_unique<juce::AudioParameterFloat>  (PID { "micADist", 1 }, "Mic A Distance", 0.0f, 1.0f, 0.15f));
    layout.add (std::make_unique<juce::AudioParameterFloat>  (PID { "micALevel", 1 }, "Mic A Level (dB)", -24.0f, 6.0f, -3.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat>  (PID { "micAPan", 1 }, "Mic A Pan", -1.0f, 1.0f, -0.25f));
    layout.add (std::make_unique<juce::AudioParameterBool>   (PID { "micAPhase", 1 }, "Mic A Phase", false));
    layout.add (std::make_unique<juce::AudioParameterBool>   (PID { "micAOn", 1 }, "Mic A Active", true));

    layout.add (std::make_unique<juce::AudioParameterChoice> (PID { "micBModel", 1 }, "Mic B Model", micModels, 1));
    layout.add (std::make_unique<juce::AudioParameterFloat>  (PID { "micBPos", 1 }, "Mic B Position", 0.0f, 1.0f, 0.65f));
    layout.add (std::make_unique<juce::AudioParameterFloat>  (PID { "micBDist", 1 }, "Mic B Distance", 0.0f, 1.0f, 0.35f));
    layout.add (std::make_unique<juce::AudioParameterFloat>  (PID { "micBLevel", 1 }, "Mic B Level (dB)", -24.0f, 6.0f, -9.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat>  (PID { "micBPan", 1 }, "Mic B Pan", -1.0f, 1.0f, 0.25f));
    layout.add (std::make_unique<juce::AudioParameterBool>   (PID { "micBPhase", 1 }, "Mic B Phase", false));
    layout.add (std::make_unique<juce::AudioParameterBool>   (PID { "micBOn", 1 }, "Mic B Active", false));

    return layout;
}

void Chicago9Processor::setParamValue (const juce::String& id, float rawValue)
{
    if (auto* p = apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (rawValue));
}

void Chicago9Processor::applyFactoryPreset (int index)
{
    // 0: Clean 40s, 1: Chicago Blues, 2: Lap Steel, 3: Dual Ribbon
    setParamValue ("bypass", 0.0f);
    setParamValue ("cab", 1.0f);
    setParamValue ("micSimOn", 1.0f);

    if (index == 0) // Clean 40s
    {
        setParamValue ("input", 2.0f); setParamValue ("volume", 3.2f); setParamValue ("sag", 0.25f);
        setParamValue ("tone", 0.80f); setParamValue ("gate", -75.0f); setParamValue ("master", -4.0f);
        setParamValue ("driveOn", 0.0f); setParamValue ("vibeOn", 0.0f); setParamValue ("delayOn", 0.0f);
        setParamValue ("reverbOn", 1.0f); setParamValue ("reverbMix", 0.18f);
        setParamValue ("cabIR", 0.0f);
        setParamValue ("micAOn", 1.0f); setParamValue ("micAModel", 1.0f); setParamValue ("micAPos", 0.40f); setParamValue ("micADist", 0.20f);
        setParamValue ("micBOn", 0.0f);
    }
    else if (index == 1) // Chicago Blues
    {
        setParamValue ("input", 10.0f); setParamValue ("volume", 7.2f); setParamValue ("sag", 0.68f);
        setParamValue ("tone", 0.66f); setParamValue ("gate", -62.0f); setParamValue ("master", -7.0f);
        setParamValue ("driveOn", 1.0f); setParamValue ("driveGain", 0.55f); setParamValue ("driveLevel", 0.72f);
        setParamValue ("vibeOn", 0.0f); setParamValue ("delayOn", 1.0f); setParamValue ("delayTime", 290.0f); setParamValue ("delayMix", 0.18f);
        setParamValue ("reverbOn", 1.0f); setParamValue ("reverbMix", 0.24f);
        setParamValue ("cabIR", 1.0f);
        setParamValue ("micAOn", 1.0f); setParamValue ("micAModel", 0.0f); setParamValue ("micAPos", 0.22f); setParamValue ("micADist", 0.08f);
        setParamValue ("micBOn", 1.0f); setParamValue ("micBModel", 3.0f); setParamValue ("micBPos", 0.55f); setParamValue ("micBDist", 0.28f);
    }
    else if (index == 2) // Lap Steel
    {
        setParamValue ("input", 4.0f); setParamValue ("volume", 4.8f); setParamValue ("sag", 0.42f);
        setParamValue ("tone", 0.85f); setParamValue ("gate", -70.0f); setParamValue ("master", -5.0f);
        setParamValue ("driveOn", 0.0f); setParamValue ("vibeOn", 1.0f); setParamValue ("vibeRate", 1.4f); setParamValue ("vibeDepth", 0.52f);
        setParamValue ("delayOn", 1.0f); setParamValue ("delayTime", 380.0f); setParamValue ("delayMix", 0.28f);
        setParamValue ("reverbOn", 1.0f); setParamValue ("reverbMix", 0.34f);
        setParamValue ("cabIR", 0.0f);
        setParamValue ("micAOn", 1.0f); setParamValue ("micAModel", 4.0f); setParamValue ("micAPos", 0.35f); setParamValue ("micADist", 0.25f);
        setParamValue ("micBOn", 0.0f);
    }
    else if (index == 3) // Dual Ribbon
    {
        setParamValue ("input", 6.0f); setParamValue ("volume", 5.8f); setParamValue ("sag", 0.55f);
        setParamValue ("tone", 0.60f); setParamValue ("gate", -68.0f); setParamValue ("master", -6.0f);
        setParamValue ("driveOn", 0.0f); setParamValue ("vibeOn", 0.0f); setParamValue ("delayOn", 0.0f);
        setParamValue ("reverbOn", 1.0f); setParamValue ("reverbMix", 0.26f);
        setParamValue ("cabIR", 2.0f);
        setParamValue ("micAOn", 1.0f); setParamValue ("micAModel", 1.0f); setParamValue ("micAPos", 0.28f); setParamValue ("micADist", 0.12f); setParamValue ("micAPan", -0.45f);
        setParamValue ("micBOn", 1.0f); setParamValue ("micBModel", 2.0f); setParamValue ("micBPos", 0.72f); setParamValue ("micBDist", 0.48f); setParamValue ("micBPan", 0.45f);
    }
}

bool Chicago9Processor::saveUserPreset (const juce::File& file) const
{
    auto state = apvts.copyState();
    {
        const juce::SpinLock::ScopedLockType lock (irNameLock);
        state.setProperty ("customIRName", customIRName, nullptr);
    }
    if (auto xml = state.createXml())
        return xml->writeTo (file);
    return false;
}

bool Chicago9Processor::loadUserPreset (const juce::File& file)
{
    if (!file.existsAsFile())
        return false;
    if (auto xml = juce::XmlDocument::parse (file))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto state = juce::ValueTree::fromXml (*xml);
            {
                const juce::SpinLock::ScopedLockType lock (irNameLock);
                customIRName = state.getProperty ("customIRName", "").toString();
            }
            apvts.replaceState (state);
            return true;
        }
    }
    return false;
}

void Chicago9Processor::loadCustomImpulseResponse (const juce::File& wavFile)
{
    if (!wavFile.existsAsFile())
        return;

    const juce::SpinLock::ScopedLockType lock (irLock);
    irConvolution.loadImpulseResponse (wavFile,
                                       juce::dsp::Convolution::Stereo::yes,
                                       juce::dsp::Convolution::Trim::yes,
                                       0);
    customIRLoaded.store (true, std::memory_order_relaxed);
    const juce::SpinLock::ScopedLockType nameLock (irNameLock);
    customIRName = wavFile.getFileNameWithoutExtension();
}

void Chicago9Processor::updateCabinetFilters (int irChoice)
{
    lastCabIRChoice = irChoice;

    double hpFreq = 125.0, p1Freq = 160.0, p1Gain = 2.0, p2Freq = 2850.0, p2Gain = 5.5, lpFreq = 5100.0;

    if (irChoice == 1)
    {
        hpFreq = 140.0; p1Freq = 220.0; p1Gain = 1.0; p2Freq = 3200.0; p2Gain = 6.5; lpFreq = 4600.0;
    }
    else if (irChoice == 2)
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

void Chicago9Processor::updateMicFilters (int micChoice, float position, float distance, MicBranch& branch)
{
    double hp = 85.0, p1Freq = 240.0, p1Gain = 1.0, p2Freq = 3400.0, p2Gain = 3.5, lp = 6800.0;

    switch (micChoice)
    {
        case 0: hp = 110.0; p1Freq = 320.0; p1Gain = 1.5; p2Freq = 4200.0; p2Gain = 4.5; lp = 6400.0; break;
        case 1: hp = 55.0;  p1Freq = 180.0; p1Gain = 2.5; p2Freq = 2400.0; p2Gain = -1.5; lp = 4700.0; break;
        case 2: hp = 68.0;  p1Freq = 210.0; p1Gain = 1.8; p2Freq = 2900.0; p2Gain = 0.5; lp = 5300.0; break;
        case 3: hp = 125.0; p1Freq = 450.0; p1Gain = 2.8; p2Freq = 3100.0; p2Gain = 2.5; lp = 5200.0; break;
        case 4: hp = 48.0;  p1Freq = 150.0; p1Gain = 1.2; p2Freq = 5200.0; p2Gain = 2.8; lp = 9500.0; break;
        default: break;
    }

    p2Freq *= (1.0 - 0.35 * (double) position);
    p2Gain -= 4.5 * (double) position;
    lp     *= (1.0 - 0.42 * (double) position);

    const double proxBoost = (1.0 - (double) distance) * ((micChoice == 1 || micChoice == 2) ? 4.5 : 2.2);
    p1Gain += proxBoost;
    const double roomLPFreq = 9500.0 - (double) distance * 6200.0;

    branch.hp.setHighPass (currentSampleRate, hp, 0.7071);
    branch.peak1.setPeak (currentSampleRate, p1Freq, 1.0, p1Gain);
    branch.peak2.setPeak (currentSampleRate, p2Freq, 1.2, p2Gain);
    branch.lp1.setLowPass (currentSampleRate, lp, 0.5412);
    branch.lp2.setLowPass (currentSampleRate, lp, 1.3066);
    branch.roomLP.setLowPass (currentSampleRate, juce::jlimit (1800.0, 12000.0, roomLPFreq), 0.7071);
}

void Chicago9Processor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;

    oversampling.initProcessing ((size_t) samplesPerBlock);
    oversampling.reset();
    setLatencySamples ((int) std::ceil (oversampling.getLatencyInSamples()));

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, 2 };
    {
        const juce::SpinLock::ScopedLockType lock (irLock);
        irConvolution.prepare (spec);
    }
    springReverb.prepare (spec);
    springReverb.reset();

    delayBuffer.setSize (2, (int) (sampleRate * 1.2), false, true, true);
    delayWritePos = 0;

    const int ringLen = std::max (2048, (int) (sampleRate * 0.20));
    tunerRing.assign ((size_t) ringLen, 0.0f);
    tunerFrame.assign ((size_t) (ringLen / 2), 0.0f);
    tunerWritePos = 0;
    tunerSampleCounter = 0;
    tunerLP.reset();
    tunerLP.setLowPass (sampleRate, 1100.0, 0.7071);
    detectedPitchHz.store (0.0f, std::memory_order_relaxed);
    tunerLevel.store (0.0f, std::memory_order_relaxed);

    vibePhase = 0.0f;

    const double fsOS = sampleRate * 4.0;
    lastCabIRChoice = -1;
    lastTone = -1.0f;
    updateCabinetFilters ((int) cabIRParam->load());

    for (auto& c : ch)
    {
        c.reset();
        c.inputHP.setHighPass (sampleRate, 82.0, 0.7071);
        c.toneLP.setLowPass (sampleRate, 4500.0, 0.7071);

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

    smoothIn.reset (fsOS, 0.015);
    smoothVol.reset (fsOS, 0.015);
    smoothMaster.reset (sampleRate, 0.015);
    smoothDriveGain.reset (sampleRate, 0.015);
    smoothDriveLevel.reset (sampleRate, 0.015);
    smoothVibeRate.reset (sampleRate, 0.020);
    smoothVibeDepth.reset (sampleRate, 0.020);
    smoothDelayTime.reset (sampleRate, 0.030);
    smoothDelayMix.reset (sampleRate, 0.015);
    smoothMicALevel.reset (sampleRate, 0.015);
    smoothMicBLevel.reset (sampleRate, 0.015);

    smoothIn.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (inputParam->load()));
    const float v = volumeParam->load() / 10.0f;
    smoothVol.setCurrentAndTargetValue (v * v);
    smoothMaster.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (masterParam->load()));
    smoothDriveGain.setCurrentAndTargetValue (driveGainParam->load());
    smoothDriveLevel.setCurrentAndTargetValue (driveLevelParam->load());
    smoothVibeRate.setCurrentAndTargetValue (vibeRateParam->load());
    smoothVibeDepth.setCurrentAndTargetValue (vibeDepthParam->load());
    smoothDelayTime.setCurrentAndTargetValue (delayTimeParam->load());
    smoothDelayMix.setCurrentAndTargetValue (delayMixParam->load());
    smoothMicALevel.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (micALevelParam->load()));
    smoothMicBLevel.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (micBLevelParam->load()));
}

bool Chicago9Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void Chicago9Processor::updateTuner (const float* leftData, const float* rightData, int numChannels, int numSamples)
{
    if (tunerRing.size() < 256 || tunerFrame.empty())
        return;

    const int ringSize = (int) tunerRing.size();
    double sumSq = 0.0;

    for (int i = 0; i < numSamples; ++i)
    {
        float mono = leftData[i];
        if (numChannels > 1 && rightData != nullptr)
            mono = 0.5f * (mono + rightData[i]);

        sumSq += (double) mono * (double) mono;
        const float filtered = tunerLP.process (mono);
        tunerRing[(size_t) tunerWritePos] = filtered;
        tunerWritePos = (tunerWritePos + 1) % ringSize;
        ++tunerSampleCounter;
    }

    const float rms = (float) std::sqrt (sumSq / (double) std::max (1, numSamples));
    tunerLevel.store (rms, std::memory_order_relaxed);

    if (tunerSampleCounter < (int) (currentSampleRate * 0.04))
        return;
    tunerSampleCounter = 0;

    if (rms < 0.002f)
    {
        detectedPitchHz.store (0.0f, std::memory_order_relaxed);
        return;
    }

    const int halfLen = (int) tunerFrame.size();
    for (int i = 0; i < halfLen; ++i)
    {
        const int idx = (tunerWritePos - halfLen + i + ringSize) % ringSize;
        tunerFrame[(size_t) i] = tunerRing[(size_t) idx];
    }

    const int minTau = std::max (2, (int) (currentSampleRate / 1200.0));
    const int maxTau = std::min (halfLen - 2, (int) (currentSampleRate / 60.0));
    if (maxTau <= minTau + 2)
        return;

    std::vector<float> diff ((size_t) maxTau + 1, 0.0f);
    for (int tau = 1; tau <= maxTau; ++tau)
    {
        double delta = 0.0;
        for (int j = 0; j < halfLen - tau; ++j)
        {
            const float d = tunerFrame[(size_t) j] - tunerFrame[(size_t) (j + tau)];
            delta += (double) d * (double) d;
        }
        diff[(size_t) tau] = (float) delta;
    }

    std::vector<float> cmnd ((size_t) maxTau + 1, 1.0f);
    double runningSum = 0.0;
    for (int tau = 1; tau <= maxTau; ++tau)
    {
        runningSum += diff[(size_t) tau];
        cmnd[(size_t) tau] = (runningSum > 1.0e-12)
            ? (diff[(size_t) tau] * (float) tau) / (float) runningSum
            : 1.0f;
    }

    int tauEstimate = -1;
    const float threshold = 0.18f;
    for (int tau = minTau; tau < maxTau; ++tau)
    {
        if (cmnd[(size_t) tau] < threshold)
        {
            while (tau + 1 < maxTau && cmnd[(size_t) (tau + 1)] < cmnd[(size_t) tau])
                ++tau;
            tauEstimate = tau;
            break;
        }
    }

    if (tauEstimate == -1)
    {
        float bestVal = 1.0e9f;
        for (int tau = minTau; tau < maxTau; ++tau)
        {
            if (cmnd[(size_t) tau] < bestVal)
            {
                bestVal = cmnd[(size_t) tau];
                tauEstimate = tau;
            }
        }
        if (bestVal > 0.45f)
        {
            detectedPitchHz.store (0.0f, std::memory_order_relaxed);
            return;
        }
    }

    float betterTau = (float) tauEstimate;
    if (tauEstimate > minTau && tauEstimate < maxTau)
    {
        const float s0 = cmnd[(size_t) (tauEstimate - 1)];
        const float s1 = cmnd[(size_t) tauEstimate];
        const float s2 = cmnd[(size_t) (tauEstimate + 1)];
        const float denom = 2.0f * (s0 - 2.0f * s1 + s2);
        if (std::abs (denom) > 1.0e-9f)
            betterTau += (s0 - s2) / denom;
    }

    const float hz = (betterTau > 0.0f) ? (float) (currentSampleRate / (double) betterTau) : 0.0f;
    if (hz >= 65.0f && hz <= 1150.0f)
        detectedPitchHz.store (hz, std::memory_order_relaxed);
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
    const int numChannels = buffer.getNumChannels();
    if (numChannels < 2 || numSamples == 0)
        return;

    if (tunerOnParam->load() > 0.5f)
        updateTuner (buffer.getReadPointer (0), buffer.getReadPointer (1), numChannels, numSamples);

    if (bypassParam->load() > 0.5f)
        return;

    // 0. Noise Gate léger + coupe-bas anti-boue à l'entrée
    const float gateThresh = juce::Decibels::decibelsToGain (gateParam->load());
    const bool gateActive = gateParam->load() > -79.0f;
    const float gateAtk = (float) (1.0 - std::exp (-1.0 / (0.002 * currentSampleRate)));
    const float gateRel = (float) (1.0 - std::exp (-1.0 / (0.080 * currentSampleRate)));

    for (int i = 0; i < numSamples; ++i)
    {
        float peak = 0.0f;
        for (int c = 0; c < 2; ++c)
            peak = std::max (peak, std::abs (buffer.getSample (c, i)));

        float gTarget = 1.0f;
        if (gateActive)
        {
            ch[0].gateEnv += (peak - ch[0].gateEnv) * (peak > ch[0].gateEnv ? gateAtk : gateRel);
            if (ch[0].gateEnv < gateThresh)
                gTarget = juce::jlimit (0.0f, 1.0f, ch[0].gateEnv / std::max (gateThresh, 1.0e-5f));
            ch[0].gateGain += (gTarget - ch[0].gateGain) * (gTarget > ch[0].gateGain ? gateAtk : gateRel);
        }

        for (int c = 0; c < 2; ++c)
        {
            float* d = buffer.getWritePointer (c);
            d[i] = ch[c].inputHP.process (d[i] * (gateActive ? ch[0].gateGain : 1.0f));
        }
    }

    // 1. Drive (paramètres lissés)
    smoothDriveGain.setTargetValue (driveGainParam->load());
    smoothDriveLevel.setTargetValue (driveLevelParam->load());
    if (driveOnParam->load() > 0.5f)
    {
        for (int i = 0; i < numSamples; ++i)
        {
            const float dGain  = 1.2f + smoothDriveGain.getNextValue() * 14.0f;
            const float dLevel = smoothDriveLevel.getNextValue();

            for (int c = 0; c < 2; ++c)
            {
                float* d = buffer.getWritePointer (c);
                auto& f = ch[c];
                float s = f.dodHP.process (d[i]) * dGain;
                s = s >= 0.0f ? std::tanh (s) : 1.18f * std::tanh (s / 1.18f);
                d[i] = f.dodLP.process (s) * dLevel * 0.7f;
            }
        }
    }
    else
    {
        smoothDriveGain.skip (numSamples);
        smoothDriveLevel.skip (numSamples);
    }

    // 2. Vibe (paramètres lissés)
    smoothVibeRate.setTargetValue (vibeRateParam->load());
    smoothVibeDepth.setTargetValue (vibeDepthParam->load());
    if (vibeOnParam->load() > 0.5f)
    {
        for (int i = 0; i < numSamples; ++i)
        {
            const float rate  = smoothVibeRate.getNextValue();
            const float depth = smoothVibeDepth.getNextValue();
            const float inc   = juce::MathConstants<float>::twoPi * rate / (float) currentSampleRate;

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
    else
    {
        smoothVibeRate.skip (numSamples);
        smoothVibeDepth.skip (numSamples);
    }

    // 3. Chaîne tubes Gibson BR-9 (suréchantillonnée x4 + lissage)
    const float inGain = juce::Decibels::decibelsToGain (inputParam->load());
    const float v      = volumeParam->load() / 10.0f;
    const float volLin = v * v;
    const float sag    = sagParam->load();
    const bool  cabOn  = cabParam->load() > 0.5f;
    const int   irChoice = (int) cabIRParam->load();
    const float toneVal  = toneParam->load();

    smoothIn.setTargetValue (inGain);
    smoothVol.setTargetValue (volLin);
    smoothMaster.setTargetValue (juce::Decibels::decibelsToGain (masterParam->load()));

    if (irChoice != lastCabIRChoice)
        updateCabinetFilters (irChoice);

    if (std::abs (toneVal - lastTone) > 0.002f)
    {
        lastTone = toneVal;
        const double cutoff = 1800.0 + (double) (toneVal * toneVal) * 7200.0;
        for (auto& c : ch)
            c.toneLP.setLowPass (currentSampleRate, cutoff, 0.7071);
    }

    juce::dsp::AudioBlock<float> block (buffer);
    auto osBlock = oversampling.processSamplesUp (block);
    const size_t n = osBlock.getNumSamples();

    for (size_t i = 0; i < n; ++i)
    {
        const float g = smoothIn.getNextValue();
        const float w = smoothVol.getNextValue();
        for (size_t c = 0; c < 2; ++c)
        {
            float* d = osBlock.getChannelPointer (c);
            d[i] = tubeChain (ch[c], d[i], g, w, sag);
        }
    }

    oversampling.processSamplesDown (block);

    // Contrôle Tone global (filtre coupe-haut musical façon ampli vintage)
    for (int c = 0; c < 2; ++c)
    {
        float* d = buffer.getWritePointer (c);
        for (int i = 0; i < numSamples; ++i)
            d[i] = ch[c].toneLP.process (d[i]);
    }

    // 4. Simulation HP / IR (thread-safe avec SpinLock)
    if (cabOn)
    {
        if (irChoice == 3 && customIRLoaded.load (std::memory_order_relaxed))
        {
            const juce::SpinLock::ScopedTryLockType lock (irLock);
            if (lock.isLocked())
            {
                juce::dsp::ProcessContextReplacing<float> ctx (block);
                irConvolution.process (ctx);
            }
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

    // 4b. Simulateur de micros (double micro A/B + délai physique de distance / phase)
    smoothMicALevel.setTargetValue (juce::Decibels::decibelsToGain (micALevelParam->load()));
    smoothMicBLevel.setTargetValue (juce::Decibels::decibelsToGain (micBLevelParam->load()));

    if (micSimOnParam->load() > 0.5f)
    {
        const bool aOn = micAOnParam->load() > 0.5f;
        const bool bOn = micBOnParam->load() > 0.5f;

        if (aOn || bOn)
        {
            const int   mA   = (int) micAModelParam->load();
            const float posA = micAPosParam->load();
            const float dstA = micADistParam->load();
            const float panA = micAPanParam->load();
            const float phA  = (micAPhaseParam->load() > 0.5f) ? -1.0f : 1.0f;
            const float delaySampA = dstA * 0.0045f * (float) currentSampleRate; // jusqu'à ~1.5m

            const int   mB   = (int) micBModelParam->load();
            const float posB = micBPosParam->load();
            const float dstB = micBDistParam->load();
            const float panB = micBPanParam->load();
            const float phB  = (micBPhaseParam->load() > 0.5f) ? -1.0f : 1.0f;
            const float delaySampB = dstB * 0.0045f * (float) currentSampleRate;

            const float panAL = phA * std::cos ((panA + 1.0f) * 0.25f * juce::MathConstants<float>::pi);
            const float panAR = phA * std::sin ((panA + 1.0f) * 0.25f * juce::MathConstants<float>::pi);
            const float panBL = phB * std::cos ((panB + 1.0f) * 0.25f * juce::MathConstants<float>::pi);
            const float panBR = phB * std::sin ((panB + 1.0f) * 0.25f * juce::MathConstants<float>::pi);

            for (int c = 0; c < 2; ++c)
            {
                updateMicFilters (mA, posA, dstA, ch[c].micA);
                updateMicFilters (mB, posB, dstB, ch[c].micB);
            }

            juce::AudioBuffer<float> dryCopy (2, numSamples);
            dryCopy.copyFrom (0, 0, buffer, 0, 0, numSamples);
            dryCopy.copyFrom (1, 0, buffer, 1, 0, numSamples);
            buffer.clear();

            for (int i = 0; i < numSamples; ++i)
            {
                const float lvlA = smoothMicALevel.getNextValue();
                const float lvlB = smoothMicBLevel.getNextValue();

                for (int c = 0; c < 2; ++c)
                {
                    const float x = dryCopy.getSample (c, i);
                    float* outL = buffer.getWritePointer (0);
                    float* outR = buffer.getWritePointer (1);

                    if (aOn)
                    {
                        auto& ma = ch[c].micA;
                        float ya = ma.processDelay (x, delaySampA);
                        ya = ma.hp.process (ya);
                        ya = ma.peak1.process (ya);
                        ya = ma.peak2.process (ya);
                        ya = ma.lp1.process (ya);
                        ya = ma.lp2.process (ya);
                        const float airA = ma.roomLP.process (ya);
                        ya = ya * (1.0f - 0.35f * dstA) + airA * (0.45f * dstA);
                        outL[i] += ya * lvlA * panAL * 0.5f;
                        outR[i] += ya * lvlA * panAR * 0.5f;
                    }
                    if (bOn)
                    {
                        auto& mb = ch[c].micB;
                        float yb = mb.processDelay (x, delaySampB);
                        yb = mb.hp.process (yb);
                        yb = mb.peak1.process (yb);
                        yb = mb.peak2.process (yb);
                        yb = mb.lp1.process (yb);
                        yb = mb.lp2.process (yb);
                        const float airB = mb.roomLP.process (yb);
                        yb = yb * (1.0f - 0.35f * dstB) + airB * (0.45f * dstB);
                        outL[i] += yb * lvlB * panBL * 0.5f;
                        outR[i] += yb * lvlB * panBR * 0.5f;
                    }
                }
            }
        }
        else
        {
            smoothMicALevel.skip (numSamples);
            smoothMicBLevel.skip (numSamples);
        }
    }
    else
    {
        smoothMicALevel.skip (numSamples);
        smoothMicBLevel.skip (numSamples);
    }

    // 5. Delay (temps et mix lissés)
    smoothDelayTime.setTargetValue (delayTimeParam->load());
    smoothDelayMix.setTargetValue (delayMixParam->load());
    if (delayOnParam->load() > 0.5f && delayBuffer.getNumSamples() > 1)
    {
        const int maxDelay = delayBuffer.getNumSamples() - 1;
        const float regen = delayRegenParam->load();

        for (int i = 0; i < numSamples; ++i)
        {
            const int delaySamples = juce::jlimit (1, maxDelay,
                (int) (smoothDelayTime.getNextValue() * 0.001f * (float) currentSampleRate));
            const float mix = smoothDelayMix.getNextValue();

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
    else
    {
        smoothDelayTime.skip (numSamples);
        smoothDelayMix.skip (numSamples);
    }

    // 6. Reverb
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

    for (int i = 0; i < numSamples; ++i)
    {
        const float m = smoothMaster.getNextValue();
        for (int c = 0; c < 2; ++c)
        {
            float* d = buffer.getWritePointer (c);
            d[i] = juce::jlimit (-1.0f, 1.0f, d[i] * m);
        }
    }
}

juce::AudioProcessorEditor* Chicago9Processor::createEditor()
{
    return new Chicago9Editor (*this);
}

void Chicago9Processor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    {
        const juce::SpinLock::ScopedLockType lock (irNameLock);
        state.setProperty ("customIRName", customIRName, nullptr);
    }
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void Chicago9Processor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto state = juce::ValueTree::fromXml (*xml);
            {
                const juce::SpinLock::ScopedLockType lock (irNameLock);
                customIRName = state.getProperty ("customIRName", "").toString();
            }
            apvts.replaceState (state);
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Chicago9Processor();
}
