#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <cmath>

// Filtre biquad (formules RBJ). L'état est en double pour rester stable à basse fréquence.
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

private:
    void set (double a0, double nb0, double nb1, double nb2, double na1, double na2) noexcept
    {
        b0 = nb0 / a0; b1 = nb1 / a0; b2 = nb2 / a0;
        a1 = na1 / a0; a2 = na2 / a0;
    }
};

// Tout ce qui est propre à un canal (gauche ou droite)
struct Channel
{
    // Partie "ampli" (tourne en suréchantillonné)
    Biquad coupHP1, plateLP1, coupHP2, plateLP2, interHP, interLP, outHP, outLP;
    // Partie "haut-parleur" (fréquence normale)
    Biquad spkHP, spkPeak1, spkPeak2, spkLP1, spkLP2;
    float sagEnv = 0.0f;

    void reset()
    {
        for (auto* f : { &coupHP1, &plateLP1, &coupHP2, &plateLP2, &interHP, &interLP, &outHP, &outLP,
                         &spkHP, &spkPeak1, &spkPeak2, &spkLP1, &spkLP2 })
            f->reset();
        sagEnv = 0.0f;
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
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float tubeChain (Channel& c, float x, float inGain, float volLin, float sag) noexcept;

    std::atomic<float>* inputParam  = nullptr;
    std::atomic<float>* volumeParam = nullptr;
    std::atomic<float>* sagParam    = nullptr;
    std::atomic<float>* masterParam = nullptr;
    std::atomic<float>* cabParam    = nullptr;

    // Suréchantillonnage x4 pour limiter l'aliasing de la saturation
    juce::dsp::Oversampling<float> oversampling { 2, 2,
        juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false };

    Channel ch[2];
    float sagAtk = 0.001f, sagRel = 0.0001f;
    float prevIn = 2.0f, prevVol = 0.25f, prevMaster = 0.5f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Chicago9Processor)
};
