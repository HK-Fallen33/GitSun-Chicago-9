#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

struct Biquad
{
    double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
    double z1 = 0.0, z2 = 0.0;

    void reset() noexcept { z1 = z2 = 0.0; }

    inline float process (float xf) noexcept
    {
        const double x = (double) xf;
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return (float) y;
    }

    void setLowPass (double fs, double f, double q)
    {
        const double w = 2.0 * juce::MathConstants<double>::pi * f / fs;
        const double cw = std::cos (w), alpha = std::sin (w) / (2.0 * q);
        set (1.0 + alpha, (1.0 - cw) * 0.5, 1.0 - cw, (1.0 - cw) * 0.5, -2.0 * cw, 1.0 - alpha);
    }

    void setHighPass (double fs, double f, double q)
    {
        const double w = 2.0 * juce::MathConstants<double>::pi * f / fs;
        const double cw = std::cos (w), alpha = std::sin (w) / (2.0 * q);
        set (1.0 + alpha, (1.0 + cw) * 0.5, -(1.0 + cw), (1.0 + cw) * 0.5, -2.0 * cw, 1.0 - alpha);
    }

    void setPeak (double fs, double f, double q, double gainDb)
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = 2.0 * juce::MathConstants<double>::pi * f / fs;
        const double cw = std::cos (w), alpha = std::sin (w) / (2.0 * q);
        set (1.0 + alpha / A, 1.0 + alpha * A, -2.0 * cw, 1.0 - alpha * A, -2.0 * cw, 1.0 - alpha / A);
    }

    void setAllPass (double fs, double f, double q)
    {
        const double w = 2.0 * juce::MathConstants<double>::pi * f / fs;
        const double cw = std::cos (w), alpha = std::sin (w) / (2.0 * q);
        const double a0 = 1.0 + alpha;
        b0 = (1.0 - alpha) / a0;
        b1 = (-2.0 * cw) / a0;
        b2 = (1.0 + alpha) / a0;
        a1 = (-2.0 * cw) / a0;
        a2 = (1.0 - alpha) / a0;
    }

private:
    void set (double a0, double nb0, double nb1, double nb2, double na1, double na2) noexcept
    {
        b0 = nb0 / a0; b1 = nb1 / a0; b2 = nb2 / a0;
        a1 = na1 / a0; a2 = na2 / a0;
    }
};

struct MicBranch
{
    Biquad hp, peak1, peak2, lp1, lp2, roomLP;
    float roomEnv = 0.0f;

    void reset()
    {
        for (auto* f : { &hp, &peak1, &peak2, &lp1, &lp2, &roomLP })
            f->reset();
        roomEnv = 0.0f;
    }
};

struct Channel
{
    Biquad coupHP1, plateLP1, coupHP2, plateLP2, interHP, interLP, outHP, outLP;
    Biquad dodHP, dodLP;
    std::array<Biquad, 4> vibeAP;
    Biquad spkHP, spkPeak1, spkPeak2, spkLP1, spkLP2;
    Biquad delayLP;
    MicBranch micA, micB;

    float sagEnv = 0.0f;
    float delayLPState = 0.0f;

    void reset()
    {
        for (auto* f : { &coupHP1, &plateLP1, &coupHP2, &plateLP2, &interHP, &interLP, &outHP, &outLP,
                         &dodHP, &dodLP, &spkHP, &spkPeak1, &spkPeak2, &spkLP1, &spkLP2, &delayLP })
            f->reset();
        for (auto& ap : vibeAP)
            ap.reset();
        micA.reset();
        micB.reset();
        sagEnv = 0.0f;
        delayLPState = 0.0f;
    }
};

class Chicago9Processor : public juce::AudioProcessor
{
public:
    Chicago9Processor();
    ~Chicago9Processor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "GitSun Chicago 9"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    void loadCustomImpulseResponse (const juce::File& wavFile);
    juce::String getCustomIRName() const { return customIRName; }
    float getDetectedPitchHz() const noexcept { return detectedPitchHz.load (std::memory_order_relaxed); }
    float getTunerLevel() const noexcept { return tunerLevel.load (std::memory_order_relaxed); }

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float tubeChain (Channel& c, float x, float inGain, float volLin, float sag) noexcept;
    void updateCabinetFilters (int irChoice);
    void updateMicFilters (int micChoice, float position, float distance, MicBranch& branch);
    void updateTuner (const float* leftData, const float* rightData, int numChannels, int numSamples);

    std::atomic<float>* inputParam  = nullptr;
    std::atomic<float>* volumeParam = nullptr;
    std::atomic<float>* sagParam    = nullptr;
    std::atomic<float>* masterParam = nullptr;
    std::atomic<float>* cabParam    = nullptr;

    std::atomic<float>* cabIRParam      = nullptr;
    std::atomic<float>* tunerOnParam    = nullptr;
    std::atomic<float>* driveOnParam    = nullptr;
    std::atomic<float>* driveGainParam  = nullptr;
    std::atomic<float>* driveLevelParam = nullptr;
    std::atomic<float>* vibeOnParam     = nullptr;
    std::atomic<float>* vibeRateParam   = nullptr;
    std::atomic<float>* vibeDepthParam  = nullptr;
    std::atomic<float>* delayOnParam    = nullptr;
    std::atomic<float>* delayTimeParam  = nullptr;
    std::atomic<float>* delayRegenParam = nullptr;
    std::atomic<float>* delayMixParam   = nullptr;
    std::atomic<float>* reverbOnParam   = nullptr;
    std::atomic<float>* reverbMixParam  = nullptr;

    // Simulateur de micros (double micro style studio/vintage : A & B)
    std::atomic<float>* micSimOnParam   = nullptr;
    std::atomic<float>* micAModelParam  = nullptr;
    std::atomic<float>* micAPosParam    = nullptr;
    std::atomic<float>* micADistParam   = nullptr;
    std::atomic<float>* micALevelParam  = nullptr;
    std::atomic<float>* micAPanParam    = nullptr;
    std::atomic<float>* micAPhaseParam  = nullptr;
    std::atomic<float>* micAOnParam     = nullptr;

    std::atomic<float>* micBModelParam  = nullptr;
    std::atomic<float>* micBPosParam    = nullptr;
    std::atomic<float>* micBDistParam   = nullptr;
    std::atomic<float>* micBLevelParam  = nullptr;
    std::atomic<float>* micBPanParam    = nullptr;
    std::atomic<float>* micBPhaseParam  = nullptr;
    std::atomic<float>* micBOnParam     = nullptr;

    juce::dsp::Oversampling<float> oversampling { 2, 2,
        juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false };

    juce::dsp::Convolution irConvolution;
    bool customIRLoaded = false;
    juce::String customIRName;
    int lastCabIRChoice = -1;

    juce::AudioBuffer<float> delayBuffer;
    int delayWritePos = 0;

    juce::dsp::Reverb springReverb;
    juce::dsp::Reverb::Parameters reverbParams;

    // Accordeur guitare (YIN)
    Biquad tunerLP;
    std::vector<float> tunerRing;
    std::vector<float> tunerFrame;
    int tunerWritePos = 0;
    int tunerSampleCounter = 0;
    std::atomic<float> detectedPitchHz { 0.0f };
    std::atomic<float> tunerLevel { 0.0f };

    double currentSampleRate = 44100.0;
    float vibePhase = 0.0f;

    Channel ch[2];
    float sagAtk = 0.001f, sagRel = 0.0001f;
    float prevIn = 2.0f, prevVol = 0.25f, prevMaster = 0.5f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Chicago9Processor)
};
