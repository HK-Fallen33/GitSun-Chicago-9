#pragma once

#include "PluginProcessor.h"

// Look "bakélite ivoire" des boutons et interrupteur chromé
class AmpLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float startAngle, float endAngle, juce::Slider&) override;

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b,
                           bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
};

class Chicago9Editor : public juce::AudioProcessorEditor
{
public:
    explicit Chicago9Editor (Chicago9Processor&);
    ~Chicago9Editor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void setupKnob (juce::Slider& s);

    Chicago9Processor& proc;
    AmpLookAndFeel laf;

    juce::Slider input, volume, sag, master;
    juce::ToggleButton cab;

    std::unique_ptr<SliderAttachment> inputAtt, volumeAtt, sagAtt, masterAtt;
    std::unique_ptr<ButtonAttachment> cabAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Chicago9Editor)
};
