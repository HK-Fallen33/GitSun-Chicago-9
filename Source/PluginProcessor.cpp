#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    // Triode (6SN7) : côté positif écrêté par le courant de grille,
    // côté négatif qui part vers le blocage -> saturation asymétrique.
    inline float triode (float x) noexcept
    {
        return x >= 0.0f ? std::tanh (x) : 1.15f * std::tanh (x / 1.15f);
    }

    // "Relu" lissée : chaque 6V6 ne conduit que sur sa demi-alternance (push-pull)
    inline float softRelu (float u) noexcept
    {
        return 0.5f * (u + std::sqrt (u * u + 0.0025f));
    }

    // Paire de 6V6 en push-pull. Le "headroom" baisse quand l'alimentation (5Y3) s'affaisse.
    inline float powerStage (float x, float headroom) noexcept
    {
        const float u   = x / headroom;
        const float pos = std::tanh (softRelu (u));
        const float neg = std::tanh (softRelu (-u * 0.96f)); // paire légèrement déséquilibrée
        return headroom * (pos - neg);
    }
}

Chicago9Processor::Chicago9Processor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    inputParam  = apvts.getRawParameterValue ("input");
    volumeParam = apvts.getRawParameterValue ("volume");
    sagParam    = apvts.getRawParameterValue ("sag");
    masterParam = apvts.getRawParameterValue ("master");
    cabParam    = apvts.getRawParameterValue ("cab");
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

    return layout;
}

void Chicago9Processor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    oversampling.initProcessing ((size_t) samplesPerBlock);
    oversampling.reset();
    setLatencySamples ((int) std::ceil (oversampling.getLatencyInSamples()));

    const double fsOS = sampleRate * 4.0;

    for (auto& c : ch)
    {
        c.reset();
        // Étage 1 : liaison 0,02 uF puis capacité parasite de plaque
        c.coupHP1.setHighPass (fsOS, 25.0, 0.7071);
        c.plateLP1.setLowPass (fsOS, 14000.0, 0.7071);
        // Étage 2
        c.coupHP2.setHighPass (fsOS, 10.0, 0.7071);
        c.plateLP2.setLowPass (fsOS, 12000.0, 0.7071);
        // Transfo inter-étage
        c.interHP.setHighPass (fsOS, 70.0, 0.7071);
        c.interLP.setLowPass (fsOS, 9000.0, 0.7071);
        // Transfo de sortie
        c.outHP.setHighPass (fsOS, 55.0, 0.7071);
        c.outLP.setLowPass (fsOS, 7500.0, 0.7071);
        // Haut-parleur 8" très simplifié (en attendant de vraies réponses impulsionnelles)
        c.spkHP.setHighPass (sampleRate, 85.0, 0.7071);
        c.spkPeak1.setPeak (sampleRate, 110.0, 1.1, 3.5);
        c.spkPeak2.setPeak (sampleRate, 2400.0, 1.0, 4.0);
        c.spkLP1.setLowPass (sampleRate, 5200.0, 0.5412);
        c.spkLP2.setLowPass (sampleRate, 5200.0, 1.3066);
    }

    // Affaissement de l'alimentation : attaque rapide, retour lent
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

float Chicago9Processor::tubeChain (Channel& c, float x, float inGain, float volLin, float sag) noexcept
{
    // 6SN7, 1re triode
    float a = -triode (x * inGain * 6.0f);
    a = c.coupHP1.process (a);
    a = c.plateLP1.process (a);

    // Potentiomètre de volume (loi logarithmique approchée)
    a *= volLin;

    // 6SN7, 2e triode
    float b = -triode (a * 8.0f);
    b = c.coupHP2.process (b);
    b = c.plateLP2.process (b);

    // Transfo inter-étage (déphaseur vers les 6V6)
    b = c.interHP.process (b);
    b = c.interLP.process (b);

    // 2 x 6V6 en push-pull, avec le sag de la 5Y3
    const float headroom = juce::jlimit (0.45f, 1.0f, 1.0f - 0.40f * sag * c.sagEnv);
    float p = powerStage (b, headroom);

    const float ap = std::abs (p);
    c.sagEnv += (ap - c.sagEnv) * (ap > c.sagEnv ? sagAtk : sagRel);

    // Transfo de sortie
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

    const float inGain = juce::Decibels::decibelsToGain (inputParam->load());
    const float v      = volumeParam->load() / 10.0f;
    const float volLin = v * v;
    const float sag    = sagParam->load();
    const float master = juce::Decibels::decibelsToGain (masterParam->load());
    const bool  cabOn  = cabParam->load() > 0.5f;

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

    for (int c = 0; c < 2; ++c)
    {
        float* d = buffer.getWritePointer (c);
        if (cabOn)
        {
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

    buffer.applyGainRamp (0, numSamples, prevMaster, master);

    // Sécurité : jamais au-delà de 0 dBFS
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
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void Chicago9Processor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Chicago9Processor();
}
