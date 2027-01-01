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

    // Micros vintages classiques (années 40/50/60)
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
    // position: 0.0 = centre du cône (brillant/agressif), 1.0 = bord (chaud/doux)
    // distance: 0.0 = collé à la grille (effet de proximité), 1.0 = reculé (pièce/air)
    double hp = 85.0, p1Freq = 240.0, p1Gain = 1.0, p2Freq = 3400.0, p2Gain = 3.5, lp = 6800.0;

    switch (micChoice)
    {
        case 0: // Dynamic 57 (présence haut-médium, coupe douce en bas/haut)
            hp = 110.0; p1Freq = 320.0; p1Gain = 1.5; p2Freq = 4200.0; p2Gain = 4.5; lp = 6400.0;
            break;
        case 1: // Ribbon 44 (RCA 1930s/40s : graves ronds, aigus soyeux)
            hp = 55.0;  p1Freq = 180.0; p1Gain = 2.5; p2Freq = 2400.0; p2Gain = -1.5; lp = 4700.0;
            break;
        case 2: // Ribbon 77-DX (vintage chaleureux, médiums creusés légers)
            hp = 68.0;  p1Freq = 210.0; p1Gain = 1.8; p2Freq = 2900.0; p2Gain = 0.5; lp = 5300.0;
            break;
        case 3: // Dynamic 55 Unidyne (années 40/50, timbre vocal/blues)
            hp = 125.0; p1Freq = 450.0; p1Gain = 2.8; p2Freq = 3100.0; p2Gain = 2.5; lp = 5200.0;
            break;
        case 4: // Condenser 47 (large membrane, plus ouvert)
            hp = 48.0;  p1Freq = 150.0; p1Gain = 1.2; p2Freq = 5200.0; p2Gain = 2.8; lp = 9500.0;
            break;
        default:
            break;
    }

    // Effet du placement (centre -> bord)
    p2Freq *= (1.0 - 0.35 * (double) position);
    p2Gain -= 4.5 * (double) position;
    lp     *= (1.0 - 0.42 * (double) position);

    // Effet de la distance (proximité -> recul)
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
    irConvolution.prepare (spec);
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

    // 1. Drive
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

    // 2. Vibe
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

    // 4b. Simulateur de micros (double micro A/B : modèle, position, distance, level, pan, phase)
    if (micSimOnParam->load() > 0.5f)
    {
        const bool aOn = micAOnParam->load() > 0.5f;
        const bool bOn = micBOnParam->load() > 0.5f;

        if (aOn || bOn)
        {
            const int   mA   = (int) micAModelParam->load();
            const float posA = micAPosParam->load();
            const float dstA = micADistParam->load();
            const float lvlA = juce::Decibels::decibelsToGain (micALevelParam->load());
            const float panA = micAPanParam->load();
            const float phA  = (micAPhaseParam->load() > 0.5f) ? -1.0f : 1.0f;

            const int   mB   = (int) micBModelParam->load();
            const float posB = micBPosParam->load();
            const float dstB = micBDistParam->load();
            const float lvlB = juce::Decibels::decibelsToGain (micBLevelParam->load());
            const float panB = micBPanParam->load();
            const float phB  = (micBPhaseParam->load() > 0.5f) ? -1.0f : 1.0f;

            const float gainAL = lvlA * phA * std::cos ((panA + 1.0f) * 0.25f * juce::MathConstants<float>::pi);
            const float gainAR = lvlA * phA * std::sin ((panA + 1.0f) * 0.25f * juce::MathConstants<float>::pi);
            const float gainBL = lvlB * phB * std::cos ((panB + 1.0f) * 0.25f * juce::MathConstants<float>::pi);
            const float gainBR = lvlB * phB * std::sin ((panB + 1.0f) * 0.25f * juce::MathConstants<float>::pi);

            for (int c = 0; c < 2; ++c)
            {
                updateMicFilters (mA, posA, dstA, ch[c].micA);
                updateMicFilters (mB, posB, dstB, ch[c].micB);
            }

            juce::AudioBuffer<float> dryCopy (2, numSamples);
            dryCopy.copyFrom (0, 0, buffer, 0, 0, numSamples);
            dryCopy.copyFrom (1, 0, buffer, 1, 0, numSamples);
            buffer.clear();

            for (int c = 0; c < 2; ++c)
            {
                const float* src = dryCopy.getReadPointer (c);
                float* outL = buffer.getWritePointer (0);
                float* outR = buffer.getWritePointer (1);

                for (int i = 0; i < numSamples; ++i)
                {
                    const float x = src[i];
                    if (aOn)
                    {
                        auto& ma = ch[c].micA;
                        float ya = ma.hp.process (x);
                        ya = ma.peak1.process (ya);
                        ya = ma.peak2.process (ya);
                        ya = ma.lp1.process (ya);
                        ya = ma.lp2.process (ya);
                        const float airA = ma.roomLP.process (ya);
                        ya = ya * (1.0f - 0.35f * dstA) + airA * (0.45f * dstA);
                        outL[i] += ya * gainAL * 0.5f;
                        outR[i] += ya * gainAR * 0.5f;
                    }
                    if (bOn)
                    {
                        auto& mb = ch[c].micB;
                        float yb = mb.hp.process (x);
                        yb = mb.peak1.process (yb);
                        yb = mb.peak2.process (yb);
                        yb = mb.lp1.process (yb);
                        yb = mb.lp2.process (yb);
                        const float airB = mb.roomLP.process (yb);
                        yb = yb * (1.0f - 0.35f * dstB) + airB * (0.45f * dstB);
                        outL[i] += yb * gainBL * 0.5f;
                        outR[i] += yb * gainBR * 0.5f;
                    }
                }
            }
        }
    }

    // 5. Delay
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
