#pragma once

#include "PluginProcessor.h"

class AmpLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float startAngle, float endAngle, juce::Slider&) override;

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b,
                           bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
};

// Module graphique style rack/pédale vintage années 40/50
class VintagePedalModule : public juce::Component
{
public:
    enum class Kind { Tuner, Drive, Vibe, Delay, Reverb };

    VintagePedalModule (Chicago9Processor& p, Kind kind);
    void paint (juce::Graphics& g) override;
    void resized() override;
    void setTunerState (float hz, float rms);

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void configureMiniKnob (juce::Slider& s);
    void drawWaveArtwork (juce::Graphics& g, juce::Rectangle<float> r, bool active) const;

    Chicago9Processor& proc;
    Kind kind;

    juce::ToggleButton bypassBtn;
    std::unique_ptr<ButtonAttachment> bypassAtt;

    juce::Slider knob1, knob2, knob3;
    juce::Label label1, label2, label3;
    std::unique_ptr<SliderAttachment> att1, att2, att3;

    float tunerHz = 0.0f;
    float tunerRms = 0.0f;
};

class FxRackDrawer : public juce::Component
{
public:
    explicit FxRackDrawer (Chicago9Processor& p);
    void paint (juce::Graphics& g) override;
    void resized() override;
    void updateTuner (float hz, float rms);

private:
    VintagePedalModule tunerMod, driveMod, vibeMod, delayMod, reverbMod;
};

class Chicago9Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Chicago9Editor (Chicago9Processor&);
    ~Chicago9Editor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    void setupKnob (juce::Slider& s);
    void timerCallback() override;
    void chooseIRFile();

    Chicago9Processor& proc;
    AmpLookAndFeel laf;

    juce::Slider input, volume, sag, master;
    juce::ToggleButton cab;
    juce::ComboBox cabIRBox;
    juce::TextButton loadIRBtn { "IR .WAV" };
    juce::TextButton fxMenuBtn { "PEDALS" };

    FxRackDrawer fxDrawer;
    std::unique_ptr<juce::FileChooser> fileChooser;

    std::unique_ptr<SliderAttachment> inputAtt, volumeAtt, sagAtt, masterAtt;
    std::unique_ptr<ButtonAttachment> cabAtt;
    std::unique_ptr<ComboAttachment> cabIRAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Chicago9Editor)
};
