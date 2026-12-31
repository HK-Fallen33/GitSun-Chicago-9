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

class FxDrawerPanel : public juce::Component
{
public:
    FxDrawerPanel (Chicago9Processor& p);
    void paint (juce::Graphics& g) override;
    void resized() override;
    void refreshTunerText (float hz);

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void setupMiniSlider (juce::Slider& s, const juce::String& suffix);

    Chicago9Processor& proc;

    juce::ToggleButton tunerBtn { "TUNER" }, driveBtn { "DOD 250" }, vibeBtn { "UNIVIBE" },
                       delayBtn { "CARBON COPY" }, reverbBtn { "SPRING" };

    juce::Slider driveGain, driveLevel, vibeRate, vibeDepth, delayTime, delayRegen, delayMix, reverbMix;
    juce::Label tunerReadout;

    std::unique_ptr<ButtonAttachment> tunerAtt, driveAtt, vibeAtt, delayAtt, reverbAtt;
    std::unique_ptr<SliderAttachment> driveGainAtt, driveLevelAtt, vibeRateAtt, vibeDepthAtt,
                                      delayTimeAtt, delayRegenAtt, delayMixAtt, reverbMixAtt;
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
    juce::TextButton fxMenuBtn { "FX & TUNER" };

    FxDrawerPanel fxPanel;
    std::unique_ptr<juce::FileChooser> fileChooser;

    std::unique_ptr<SliderAttachment> inputAtt, volumeAtt, sagAtt, masterAtt;
    std::unique_ptr<ButtonAttachment> cabAtt;
    std::unique_ptr<ComboAttachment> cabIRAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Chicago9Editor)
};
