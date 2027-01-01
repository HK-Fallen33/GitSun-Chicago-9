#include "PluginEditor.h"

namespace
{
    struct TunerInfo
    {
        juce::String note;
        float cents = 0.0f;
        bool valid = false;
    };

    TunerInfo analyzePitch (float hz, float rms)
    {
        if (rms < 0.002f || hz < 65.0f || hz > 1150.0f)
            return {};

        const float midi = 69.0f + 12.0f * std::log2 (hz / 440.0f);
        const int nearest = (int) std::round (midi);
        const float cents = juce::jlimit (-50.0f, 50.0f, (midi - (float) nearest) * 100.0f);

        static const char* notes[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        const int noteIdx = ((nearest % 12) + 12) % 12;
        const int octave = (nearest / 12) - 1;

        return { juce::String (notes[noteIdx]) + juce::String (octave), cents, true };
    }
}

void AmpLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                       float sliderPos, float startAngle, float endAngle, juce::Slider&)
{
    const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (3.0f);
    const float r  = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto  c  = bounds.getCentre();
    const float kr = r - 5.5f;
    const float angle = startAngle + sliderPos * (endAngle - startAngle);

    auto polar = [&] (float a, float rad)
    {
        return juce::Point<float> (c.x + rad * std::sin (a), c.y - rad * std::cos (a));
    };

    g.setColour (juce::Colour (0xffd9c48a));
    for (int i = 0; i <= 10; ++i)
    {
        const auto p = polar (startAngle + (float) i / 10.0f * (endAngle - startAngle), r - 1.2f);
        const float d = (i % 5 == 0) ? 2.5f : 1.6f;
        g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (p));
    }

    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (juce::Rectangle<float> (kr * 2.0f + 3.0f, kr * 2.0f + 3.0f).withCentre (c.translated (1.2f, 2.0f)));

    g.setColour (juce::Colour (0xff4a3a22));
    g.fillEllipse (juce::Rectangle<float> (kr * 2.0f + 2.5f, kr * 2.0f + 2.5f).withCentre (c));

    juce::ColourGradient grad (juce::Colour (0xfff6e9c8), c.x - kr * 0.4f, c.y - kr * 0.5f,
                               juce::Colour (0xffb59a5a), c.x + kr * 0.8f, c.y + kr * 0.9f, true);
    g.setGradientFill (grad);
    g.fillEllipse (juce::Rectangle<float> (kr * 2.0f, kr * 2.0f).withCentre (c));

    g.setColour (juce::Colour (0xff3a2a18));
    g.drawLine (juce::Line<float> (polar (angle, kr * 0.2f), polar (angle, kr * 0.88f)), 2.4f);
}

void AmpLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& btn, bool, bool)
{
    const auto b = btn.getLocalBounds().toFloat();
    const auto c = b.getCentre();
    const bool on = btn.getToggleState();

    const auto lamp = juce::Rectangle<float> (9.0f, 9.0f).withCentre ({ c.x, b.getY() + 8.0f });
    if (on)
    {
        g.setColour (juce::Colour (0x55ff5a3c));
        g.fillEllipse (lamp.expanded (4.0f));
    }
    g.setColour (on ? juce::Colour (0xffff6a48) : juce::Colour (0xff4a1c14));
    g.fillEllipse (lamp);
    g.setColour (juce::Colour (0xff9b9890));
    g.drawEllipse (lamp, 1.4f);

    const auto base = juce::Point<float> (c.x, c.y + 7.0f);
    g.setColour (juce::Colour (0xff6d6a62));
    g.fillEllipse (juce::Rectangle<float> (24.0f, 24.0f).withCentre (base));
    g.setColour (juce::Colour (0xffbdb9ae));
    g.fillEllipse (juce::Rectangle<float> (20.0f, 20.0f).withCentre (base));

    const auto tip = juce::Point<float> (base.x, base.y + (on ? -17.0f : 17.0f));
    g.setColour (juce::Colour (0xffd7d4cb));
    g.drawLine (juce::Line<float> (base, tip), 4.5f);
    g.fillEllipse (juce::Rectangle<float> (9.0f, 9.0f).withCentre (tip));
    g.setColour (juce::Colour (0xff7d7a72));
    g.drawEllipse (juce::Rectangle<float> (9.0f, 9.0f).withCentre (tip), 1.0f);
}

void MiniKnobLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float startAngle, float endAngle, juce::Slider&)
{
    const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (2.0f);
    const float r  = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto  c  = bounds.getCentre();
    const float kr = juce::jmax (4.0f, r - 3.5f);
    const float angle = startAngle + sliderPos * (endAngle - startAngle);

    auto polar = [&] (float a, float rad)
    {
        return juce::Point<float> (c.x + rad * std::sin (a), c.y - rad * std::cos (a));
    };

    g.setColour (juce::Colour (0x663a2a18));
    g.fillEllipse (juce::Rectangle<float> (kr * 2.0f + 2.0f, kr * 2.0f + 2.0f).withCentre (c.translated (0.8f, 1.4f)));

    g.setColour (juce::Colour (0xff3c2d1c));
    g.fillEllipse (juce::Rectangle<float> (kr * 2.0f + 1.6f, kr * 2.0f + 1.6f).withCentre (c));

    juce::ColourGradient grad (juce::Colour (0xfff4e5be), c.x - kr * 0.4f, c.y - kr * 0.5f,
                               juce::Colour (0xff9d7f45), c.x + kr * 0.7f, c.y + kr * 0.8f, true);
    g.setGradientFill (grad);
    g.fillEllipse (juce::Rectangle<float> (kr * 2.0f, kr * 2.0f).withCentre (c));

    g.setColour (juce::Colour (0xff261b10));
    g.drawLine (juce::Line<float> (polar (angle, kr * 0.15f), polar (angle, kr * 0.88f)), 2.2f);
}

VintagePedalModule::VintagePedalModule (Chicago9Processor& p, Kind k) : proc (p), kind (k)
{
    bypassBtn.setClickingTogglesState (true);
    bypassBtn.setColour (juce::ToggleButton::tickColourId, juce::Colours::transparentBlack);
    bypassBtn.setColour (juce::ToggleButton::tickDisabledColourId, juce::Colours::transparentBlack);
    bypassBtn.setWantsKeyboardFocus (false);
    addAndMakeVisible (bypassBtn);

    auto initLabel = [&] (juce::Label& l, const juce::String& text)
    {
        l.setText (text, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        l.setFont (juce::Font (juce::FontOptions (7.8f, juce::Font::bold)));
        l.setColour (juce::Label::textColourId, juce::Colour (0xff2b2116));
        addAndMakeVisible (l);
    };

    if (kind == Kind::Tuner)
        bypassAtt = std::make_unique<ButtonAttachment> (proc.apvts, "tunerOn", bypassBtn);
    else if (kind == Kind::Drive)
    {
        bypassAtt = std::make_unique<ButtonAttachment> (proc.apvts, "driveOn", bypassBtn);
        configureMiniKnob (knob1); configureMiniKnob (knob2);
        att1 = std::make_unique<SliderAttachment> (proc.apvts, "driveGain",  knob1);
        att2 = std::make_unique<SliderAttachment> (proc.apvts, "driveLevel", knob2);
        initLabel (label1, "GAIN"); initLabel (label2, "LEVEL");
    }
    else if (kind == Kind::Vibe)
    {
        bypassAtt = std::make_unique<ButtonAttachment> (proc.apvts, "vibeOn", bypassBtn);
        configureMiniKnob (knob1); configureMiniKnob (knob2);
        att1 = std::make_unique<SliderAttachment> (proc.apvts, "vibeRate",  knob1);
        att2 = std::make_unique<SliderAttachment> (proc.apvts, "vibeDepth", knob2);
        initLabel (label1, "RATE"); initLabel (label2, "DEPTH");
    }
    else if (kind == Kind::Delay)
    {
        bypassAtt = std::make_unique<ButtonAttachment> (proc.apvts, "delayOn", bypassBtn);
        configureMiniKnob (knob1); configureMiniKnob (knob2); configureMiniKnob (knob3);
        att1 = std::make_unique<SliderAttachment> (proc.apvts, "delayTime",  knob1);
        att2 = std::make_unique<SliderAttachment> (proc.apvts, "delayRegen", knob2);
        att3 = std::make_unique<SliderAttachment> (proc.apvts, "delayMix",   knob3);
        initLabel (label1, "TIME"); initLabel (label2, "REGEN"); initLabel (label3, "MIX");
    }
    else if (kind == Kind::Reverb)
    {
        bypassAtt = std::make_unique<ButtonAttachment> (proc.apvts, "reverbOn", bypassBtn);
        configureMiniKnob (knob1);
        att1 = std::make_unique<SliderAttachment> (proc.apvts, "reverbMix", knob1);
        initLabel (label1, "MIX");
    }
}

VintagePedalModule::~VintagePedalModule()
{
    for (auto* s : { &knob1, &knob2, &knob3 })
        s->setLookAndFeel (nullptr);
}

void VintagePedalModule::configureMiniKnob (juce::Slider& s)
{
    s.setLookAndFeel (&miniKnobLaf);
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    s.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                           juce::MathConstants<float>::pi * 2.8f, true);
    s.setColour (juce::Slider::thumbColourId, juce::Colours::transparentBlack);
    s.setColour (juce::Slider::rotarySliderFillColourId, juce::Colours::transparentBlack);
    s.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colours::transparentBlack);
    s.setPopupDisplayEnabled (true, true, this);
    addAndMakeVisible (s);
}

void VintagePedalModule::setTunerState (float hz, float rms)
{
    tunerHz = hz;
    tunerRms = rms;
    if (kind == Kind::Tuner)
        repaint();
}

void VintagePedalModule::drawWaveArtwork (juce::Graphics& g, juce::Rectangle<float> r, bool active) const
{
    g.setColour (active ? juce::Colour (0xff3a2614) : juce::Colour (0xff7c6e58));
    juce::Path p;

    if (kind == Kind::Tuner)
    {
        const bool on = bypassBtn.getToggleState();
        const auto info = on ? analyzePitch (tunerHz, tunerRms) : TunerInfo{};

        g.setColour (juce::Colour (0xff1f1913));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (juce::Colour (0xffb69b61));
        g.drawRoundedRectangle (r, 4.0f, 1.2f);

        const float cx = r.getCentreX();
        const float topY = r.getY() + 8.0f;
        const float botY = r.getBottom() - 24.0f;
        g.setColour (juce::Colour (0xff8a7750));
        for (int i = -4; i <= 4; ++i)
        {
            const float x = cx + (float) i * (r.getWidth() * 0.09f);
            g.drawLine (x, topY + 6.0f, x, topY + ((i == 0) ? 18.0f : 12.0f), (i == 0) ? 2.0f : 1.0f);
        }

        float needleX = cx;
        juce::Colour needleCol (0xff6e6556);
        if (info.valid)
        {
            needleX = cx + (info.cents / 50.0f) * (r.getWidth() * 0.40f);
            needleCol = (std::abs (info.cents) <= 4.0f) ? juce::Colour (0xff6fe08a) : juce::Colour (0xffff8552);
        }
        g.setColour (needleCol);
        g.drawLine (cx, botY, needleX, topY + 4.0f, 2.2f);

        g.setColour (juce::Colour (0xfff3e4be));
        g.setFont (juce::Font (juce::FontOptions (15.0f, juce::Font::bold)));
        g.drawText (info.valid ? info.note : (on ? "--" : "OFF"),
                    juce::Rectangle<int> ((int) r.getX(), (int) (r.getBottom() - 24.0f), (int) r.getWidth(), 16),
                    juce::Justification::centred);

        g.setColour (juce::Colour (0xffc9b27a));
        g.setFont (juce::Font (juce::FontOptions (8.5f, juce::Font::plain)));
        const juce::String hzTxt = info.valid ? (juce::String (tunerHz, 1) + " Hz") : "GUITAR";
        g.drawText (hzTxt, juce::Rectangle<int> ((int) r.getX(), (int) (r.getBottom() - 11.0f), (int) r.getWidth(), 11),
                    juce::Justification::centred);
        return;
    }

    const float w = r.getWidth();
    const float h = r.getHeight();
    const float cy = r.getCentreY();
    const int steps = 48;

    for (int i = 0; i <= steps; ++i)
    {
        const float t = (float) i / (float) steps;
        const float x = r.getX() + t * w;
        float y = cy;

        if (kind == Kind::Drive)
            y = cy - juce::jlimit (-0.75f, 0.75f, std::sin (t * juce::MathConstants<float>::twoPi * 3.0f) * 2.2f) * (h * 0.38f);
        else if (kind == Kind::Vibe)
            y = cy - std::sin (t * juce::MathConstants<float>::twoPi * 4.0f) * (0.55f + 0.45f * std::sin (t * juce::MathConstants<float>::twoPi * 1.5f)) * (h * 0.38f);
        else if (kind == Kind::Delay)
            y = cy - std::sin (t * juce::MathConstants<float>::twoPi * 5.0f) * std::exp (-t * 2.1f) * (h * 0.42f);
        else if (kind == Kind::Reverb)
            y = cy - std::sin (t * juce::MathConstants<float>::twoPi * 6.5f) * std::sin (t * juce::MathConstants<float>::pi) * (h * 0.36f);

        if (i == 0) p.startNewSubPath (x, y);
        else       p.lineTo (x, y);
    }
    g.strokePath (p, juce::PathStrokeType (active ? 2.4f : 1.6f));
}

void VintagePedalModule::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced (2.0f);
    const bool active = bypassBtn.getToggleState();

    juce::ColourGradient plateGrad (
        active ? juce::Colour (0xffe8d6a8) : juce::Colour (0xffb9aa89),
        0.0f, bounds.getY(),
        active ? juce::Colour (0xffb99a5d) : juce::Colour (0xff82755d),
        0.0f, bounds.getBottom(), false);
    g.setGradientFill (plateGrad);
    g.fillRoundedRectangle (bounds, 5.0f);

    g.setColour (active ? juce::Colour (0xff5c431f) : juce::Colour (0xff3a3228));
    g.drawRoundedRectangle (bounds, 5.0f, 1.5f);

    g.setColour (juce::Colour (0xff5b5142));
    for (auto pt : { bounds.getTopLeft().translated (5.0f, 5.0f),
                     bounds.getTopRight().translated (-5.0f, 5.0f),
                     bounds.getBottomLeft().translated (5.0f, -5.0f),
                     bounds.getBottomRight().translated (-5.0f, -5.0f) })
        g.fillEllipse (juce::Rectangle<float> (3.5f, 3.5f).withCentre (pt));

    drawWaveArtwork (g, { bounds.getX() + 7.0f, bounds.getY() + 76.0f, bounds.getWidth() - 14.0f, 82.0f }, active);

    juce::String title = "TUNER";
    if (kind == Kind::Drive)  title = "DRIVE";
    if (kind == Kind::Vibe)   title = "VIBE";
    if (kind == Kind::Delay)  title = "DELAY";
    if (kind == Kind::Reverb) title = "REVERB";

    g.setColour (juce::Colour (0xff23190f));
    g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
    g.drawText (title, juce::Rectangle<int> ((int) bounds.getX(), (int) (bounds.getBottom() - 48.0f), (int) bounds.getWidth(), 18),
                juce::Justification::centred);

    const auto swRect = juce::Rectangle<float> (44.0f, 22.0f).withCentre ({ bounds.getCentreX(), bounds.getBottom() - 18.0f });
    g.setColour (juce::Colour (0xff3a2f23));
    g.fillRoundedRectangle (swRect, 4.0f);
    g.setColour (juce::Colour (0xff9b8558));
    g.drawRoundedRectangle (swRect, 4.0f, 1.0f);

    const auto led = juce::Rectangle<float> (11.0f, 11.0f).withCentre (swRect.getCentre());
    if (active)
    {
        g.setColour (juce::Colour (0x88ff6338));
        g.fillEllipse (led.expanded (5.0f));
    }
    g.setColour (active ? juce::Colour (0xffff5b36) : juce::Colour (0xff493e33));
    g.fillEllipse (led);
    g.setColour (juce::Colour (0xff1f1811));
    g.drawEllipse (led, 1.2f);
}

void VintagePedalModule::resized()
{
    auto area = getLocalBounds().reduced (6, 8);
    auto top = area.removeFromTop (64);

    if (kind == Kind::Drive || kind == Kind::Vibe)
    {
        const int w = top.getWidth() / 2;
        auto k1 = top.removeFromLeft (w);
        auto k2 = top;
        label1.setBounds (k1.removeFromTop (14)); knob1.setBounds (k1.withSizeKeepingCentre (42, 42));
        label2.setBounds (k2.removeFromTop (14)); knob2.setBounds (k2.withSizeKeepingCentre (42, 42));
    }
    else if (kind == Kind::Delay)
    {
        const int w = top.getWidth() / 3;
        auto k1 = top.removeFromLeft (w);
        auto k2 = top.removeFromLeft (w);
        auto k3 = top;
        label1.setBounds (k1.removeFromTop (14)); knob1.setBounds (k1.withSizeKeepingCentre (36, 36));
        label2.setBounds (k2.removeFromTop (14)); knob2.setBounds (k2.withSizeKeepingCentre (36, 36));
        label3.setBounds (k3.removeFromTop (14)); knob3.setBounds (k3.withSizeKeepingCentre (36, 36));
    }
    else if (kind == Kind::Reverb)
    {
        label1.setBounds (top.removeFromTop (14));
        knob1.setBounds (top.withSizeKeepingCentre (44, 44));
    }

    bypassBtn.setBounds (getLocalBounds().getWidth() / 2 - 26, getHeight() - 32, 52, 26);
}

FxRackDrawer::FxRackDrawer (Chicago9Processor& p)
    : tunerMod  (p, VintagePedalModule::Kind::Tuner),
      driveMod  (p, VintagePedalModule::Kind::Drive),
      vibeMod   (p, VintagePedalModule::Kind::Vibe),
      delayMod  (p, VintagePedalModule::Kind::Delay),
      reverbMod (p, VintagePedalModule::Kind::Reverb)
{
    for (auto* m : { &tunerMod, &driveMod, &vibeMod, &delayMod, &reverbMod })
        addAndMakeVisible (m);
}

void FxRackDrawer::updateTuner (float hz, float rms) { tunerMod.setTunerState (hz, rms); }

void FxRackDrawer::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xf217120d));
    g.setColour (juce::Colour (0xffd9c48a));
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.5f), 8.0f, 1.5f);
}

void FxRackDrawer::resized()
{
    auto area = getLocalBounds().reduced (8);
    const int w = area.getWidth() / 5;
    for (auto* m : { &tunerMod, &driveMod, &vibeMod, &delayMod, &reverbMod })
        m->setBounds (area.removeFromLeft (w));
}

MicStripPanel::MicStripPanel (Chicago9Processor& p, bool b) : proc (p), isMicB (b)
{
    const juce::String pfx = isMicB ? "micB" : "micA";

    modelBox.addItem ("Dynamic 57", 1);
    modelBox.addItem ("Ribbon 44 (RCA)", 2);
    modelBox.addItem ("Ribbon 77-DX", 3);
    modelBox.addItem ("Dynamic 55 (Unidyne)", 4);
    modelBox.addItem ("Condenser 47", 5);
    addAndMakeVisible (modelBox);

    setupKnob (posKnob,   "POSITION");
    setupKnob (distKnob,  "DISTANCE");
    setupKnob (levelKnob, "LEVEL");
    setupKnob (panKnob,   "PAN");

    phaseBtn.setClickingTogglesState (true);
    activeBtn.setClickingTogglesState (true);
    addAndMakeVisible (phaseBtn);
    addAndMakeVisible (activeBtn);

    modelAtt  = std::make_unique<ComboAttachment>  (proc.apvts, pfx + "Model", modelBox);
    posAtt    = std::make_unique<SliderAttachment> (proc.apvts, pfx + "Pos",   posKnob);
    distAtt   = std::make_unique<SliderAttachment> (proc.apvts, pfx + "Dist",  distKnob);
    levelAtt  = std::make_unique<SliderAttachment> (proc.apvts, pfx + "Level", levelKnob);
    panAtt    = std::make_unique<SliderAttachment> (proc.apvts, pfx + "Pan",   panKnob);
    phaseAtt  = std::make_unique<ButtonAttachment> (proc.apvts, pfx + "Phase", phaseBtn);
    activeAtt = std::make_unique<ButtonAttachment> (proc.apvts, pfx + "On",    activeBtn);
}

MicStripPanel::~MicStripPanel()
{
    for (auto* s : { &posKnob, &distKnob, &levelKnob, &panKnob })
        s->setLookAndFeel (nullptr);
}

void MicStripPanel::setupKnob (juce::Slider& s, const juce::String& txt)
{
    s.setLookAndFeel (&knobLaf);
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    s.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                           juce::MathConstants<float>::pi * 2.8f, true);
    s.setColour (juce::Slider::thumbColourId, juce::Colours::transparentBlack);
    s.setColour (juce::Slider::rotarySliderFillColourId, juce::Colours::transparentBlack);
    s.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colours::transparentBlack);
    s.setPopupDisplayEnabled (true, true, this);
    addAndMakeVisible (s);

    auto* lbl = (txt == "POSITION") ? &posLbl : (txt == "DISTANCE") ? &distLbl : (txt == "LEVEL") ? &levelLbl : &panLbl;
    lbl->setText (txt, juce::dontSendNotification);
    lbl->setJustificationType (juce::Justification::centred);
    lbl->setFont (juce::Font (juce::FontOptions (8.5f, juce::Font::bold)));
    lbl->setColour (juce::Label::textColourId, juce::Colour (0xffd9c48a));
    addAndMakeVisible (*lbl);
}

void MicStripPanel::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat().reduced (2.0f);
    g.setColour (juce::Colour (0xff231c15));
    g.fillRoundedRectangle (b, 6.0f);
    g.setColour (juce::Colour (0xff8a7442));
    g.drawRoundedRectangle (b, 6.0f, 1.2f);
}

void MicStripPanel::resized()
{
    auto area = getLocalBounds().reduced (8, 8);
    modelBox.setBounds (area.removeFromTop (24));
    area.removeFromTop (6);

    auto placeKnob = [&] (juce::Slider& k, juce::Label& l)
    {
        auto row = area.removeFromTop (44);
        k.setBounds (row.withSizeKeepingCentre (34, 34));
        l.setBounds (area.removeFromTop (12));
    };

    placeKnob (posKnob, posLbl);
    placeKnob (distKnob, distLbl);
    placeKnob (levelKnob, levelLbl);
    placeKnob (panKnob, panLbl);

    auto bottom = area.removeFromBottom (42);
    phaseBtn.setBounds (bottom.removeFromTop (19));
    activeBtn.setBounds (bottom.removeFromTop (20));
}

MicSimDrawer::MicSimDrawer (Chicago9Processor& p) : proc (p), micA (p, false), micB (p, true)
{
    micSimOnBtn.setClickingTogglesState (true);
    addAndMakeVisible (micSimOnBtn);
    micSimOnAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "micSimOn", micSimOnBtn);
    addAndMakeVisible (micA);
    addAndMakeVisible (micB);
}

void MicSimDrawer::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xf515110c));
    g.setColour (juce::Colour (0xffd9c48a));
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.5f), 8.0f, 1.5f);

    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawText ("DUAL MICROPHONE SIMULATOR (40s/50s)", 14, 8, 280, 20, juce::Justification::left);
}

void MicSimDrawer::resized()
{
    micSimOnBtn.setBounds (getWidth() - 102, 7, 90, 22);
    auto strips = getLocalBounds().reduced (8).withTrimmedTop (26);
    const int halfW = strips.getWidth() / 2;
    micA.setBounds (strips.removeFromLeft (halfW).reduced (2));
    micB.setBounds (strips.reduced (2));
}

Chicago9Editor::Chicago9Editor (Chicago9Processor& p)
    : AudioProcessorEditor (&p), proc (p), fxDrawer (p), micDrawer (p)
{
    setupKnob (input);
    setupKnob (gate);
    setupKnob (tone);
    setupKnob (volume);
    setupKnob (sag);
    setupKnob (master);

    cab.setLookAndFeel (&laf);
    addAndMakeVisible (cab);

    bypassBtn.setClickingTogglesState (true);
    addAndMakeVisible (bypassBtn);

    cabIRBox.addItem ("1x8\" Lap Steel (Champ)", 1);
    cabIRBox.addItem ("1x8\" Ceramic Low-Eff",   2);
    cabIRBox.addItem ("1x10\" Studio",           3);
    cabIRBox.addItem ("Custom WAV IR",           4);
    addAndMakeVisible (cabIRBox);

    presetBox.addItem ("Clean 40s",     1);
    presetBox.addItem ("Chicago Blues", 2);
    presetBox.addItem ("Lap Steel",     3);
    presetBox.addItem ("Dual Ribbon",   4);
    presetBox.setTextWhenNothingSelected ("PRESET");
    presetBox.onChange = [this]
    {
        if (presetBox.getSelectedId() > 0)
            proc.applyFactoryPreset (presetBox.getSelectedId() - 1);
    };
    addAndMakeVisible (presetBox);

    loadIRBtn.onClick = [this] { chooseIRFile(); };
    addAndMakeVisible (loadIRBtn);

    savePresetBtn.onClick = [this] { savePresetFile(); };
    loadPresetBtn.onClick = [this] { loadPresetFile(); };
    addAndMakeVisible (savePresetBtn);
    addAndMakeVisible (loadPresetBtn);

    fxMenuBtn.setClickingTogglesState (true);
    fxMenuBtn.onClick = [this]
    {
        const bool showFx = fxMenuBtn.getToggleState();
        fxDrawer.setVisible (showFx);
        if (showFx) { micMenuBtn.setToggleState (false, juce::dontSendNotification); micDrawer.setVisible (false); }
    };
    addAndMakeVisible (fxMenuBtn);

    micMenuBtn.setClickingTogglesState (true);
    micMenuBtn.onClick = [this]
    {
        const bool showMic = micMenuBtn.getToggleState();
        micDrawer.setVisible (showMic);
        if (showMic) { fxMenuBtn.setToggleState (false, juce::dontSendNotification); fxDrawer.setVisible (false); }
    };
    addAndMakeVisible (micMenuBtn);

    irStatusLabel.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::plain)));
    irStatusLabel.setColour (juce::Label::textColourId, juce::Colour (0xffc9b27a));
    irStatusLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (irStatusLabel);

    fxDrawer.setVisible (false);
    addChildComponent (fxDrawer);

    micDrawer.setVisible (false);
    addChildComponent (micDrawer);

    inputAtt  = std::make_unique<SliderAttachment> (proc.apvts, "input",  input);
    gateAtt   = std::make_unique<SliderAttachment> (proc.apvts, "gate",   gate);
    toneAtt   = std::make_unique<SliderAttachment> (proc.apvts, "tone",   tone);
    volumeAtt = std::make_unique<SliderAttachment> (proc.apvts, "volume", volume);
    sagAtt    = std::make_unique<SliderAttachment> (proc.apvts, "sag",    sag);
    masterAtt = std::make_unique<SliderAttachment> (proc.apvts, "master", master);
    cabAtt    = std::make_unique<ButtonAttachment> (proc.apvts, "cab",    cab);
    bypassAtt = std::make_unique<ButtonAttachment> (proc.apvts, "bypass", bypassBtn);
    cabIRAtt  = std::make_unique<ComboAttachment>  (proc.apvts, "cabIR",  cabIRBox);

    setSize (620, 530);
    startTimerHz (25);
}

Chicago9Editor::~Chicago9Editor()
{
    stopTimer();
    for (auto* s : { &input, &gate, &tone, &volume, &sag, &master })
        s->setLookAndFeel (nullptr);
    cab.setLookAndFeel (nullptr);
}

void Chicago9Editor::chooseIRFile()
{
    fileChooser = std::make_unique<juce::FileChooser> ("Choisir une IR (.wav)", juce::File{}, "*.wav");
    fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this] (const juce::FileChooser& fc)
        {
            const auto file = fc.getResult();
            if (file.existsAsFile())
            {
                proc.loadCustomImpulseResponse (file);
                cabIRBox.setSelectedId (4, juce::sendNotificationSync);
                irStatusLabel.setText ("IR: " + file.getFileNameWithoutExtension(), juce::dontSendNotification);
            }
        });
}

void Chicago9Editor::savePresetFile()
{
    fileChooser = std::make_unique<juce::FileChooser> ("Sauvegarder un preset (.xml)", juce::File{}, "*.xml");
    fileChooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
        [this] (const juce::FileChooser& fc)
        {
            auto file = fc.getResult();
            if (file != juce::File{})
                proc.saveUserPreset (file.withFileExtension ("xml"));
        });
}

void Chicago9Editor::loadPresetFile()
{
    fileChooser = std::make_unique<juce::FileChooser> ("Charger un preset (.xml)", juce::File{}, "*.xml");
    fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this] (const juce::FileChooser& fc)
        {
            const auto file = fc.getResult();
            if (file.existsAsFile())
                proc.loadUserPreset (file);
        });
}

void Chicago9Editor::timerCallback()
{
    if (fxDrawer.isVisible())
        fxDrawer.updateTuner (proc.getDetectedPitchHz(), proc.getTunerLevel());

    const auto name = proc.getCustomIRName();
    if (name.isNotEmpty() && proc.hasCustomIRLoaded())
        irStatusLabel.setText ("IR: " + name, juce::dontSendNotification);
    else
        irStatusLabel.setText ("IR: interne", juce::dontSendNotification);
}

void Chicago9Editor::setupKnob (juce::Slider& s)
{
    s.setLookAndFeel (&laf);
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    s.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                           juce::MathConstants<float>::pi * 2.8f, true);
    s.setPopupDisplayEnabled (true, true, this);
    addAndMakeVisible (s);
}

void Chicago9Editor::resized()
{
    // Barre du haut : Presets + IR + Bypass + Drawers
    presetBox.setBounds (24, 12, 128, 24);
    savePresetBtn.setBounds (156, 12, 48, 24);
    loadPresetBtn.setBounds (208, 12, 48, 24);

    cabIRBox.setBounds (266, 12, 156, 24);
    loadIRBtn.setBounds (426, 12, 62, 24);

    micMenuBtn.setBounds (496, 12, 48, 24);
    fxMenuBtn.setBounds (548, 12, 48, 24);

    irStatusLabel.setBounds (24, 38, 240, 16);
    bypassBtn.setBounds (510, 36, 86, 20);

    // Panneau de commandes (7 colonnes : Input, Gate, Tone, Volume, Sag, Master, Cab)
    const auto panel = juce::Rectangle<int> (24, 396, 572, 114).reduced (10, 10);
    const int colW = panel.getWidth() / 7;

    juce::Component* items[7] = { &input, &gate, &tone, &volume, &sag, &master, &cab };
    for (int i = 0; i < 7; ++i)
    {
        const juce::Rectangle<int> col (panel.getX() + i * colW, panel.getY(), colW, 64);
        items[i]->setBounds (col.withSizeKeepingCentre (58, 58));
    }

    fxDrawer.setBounds (44, 72, 532, 296);
    micDrawer.setBounds (44, 72, 532, 296);
}

void Chicago9Editor::paint (juce::Graphics& g)
{
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a332c), 0.0f, 0.0f,
                                             juce::Colour (0xff1d1915), 0.0f, (float) getHeight(), false));
    g.fillAll();

    const auto body = juce::Rectangle<float> (40.0f, 64.0f, 540.0f, 312.0f);

    juce::Path handle;
    handle.startNewSubPath (230.0f, 62.0f);
    handle.quadraticTo (310.0f, 10.0f, 390.0f, 62.0f);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.strokePath (handle, juce::PathStrokeType (7.0f), juce::AffineTransform::translation (0.0f, 3.0f));
    g.setColour (juce::Colour (0xffcdb272));
    g.strokePath (handle, juce::PathStrokeType (6.0f));
    g.setColour (juce::Colour (0xff8a7442));
    g.strokePath (handle, juce::PathStrokeType (1.5f));
    g.setColour (juce::Colour (0xff8c8a84));
    g.fillRoundedRectangle (218.0f, 57.0f, 24.0f, 8.0f, 2.0f);
    g.fillRoundedRectangle (378.0f, 57.0f, 24.0f, 8.0f, 2.0f);

    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.fillRoundedRectangle (body.translated (0.0f, 6.0f).expanded (2.0f), 24.0f);

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffeadaa6), 0.0f, body.getY(),
                                             juce::Colour (0xffd3bc80), 0.0f, body.getBottom(), false));
    g.fillRoundedRectangle (body, 22.0f);

    {
        juce::Path clip;
        clip.addRoundedRectangle (body, 22.0f);
        g.saveState();
        g.reduceClipRegion (clip, juce::AffineTransform());

        g.setColour (juce::Colour (0xff6b5428).withAlpha (0.05f));
        for (float yy = body.getY(); yy < body.getBottom(); yy += 3.0f)
            g.drawHorizontalLine ((int) yy, body.getX(), body.getRight());
        for (float xx = body.getX(); xx < body.getRight(); xx += 3.0f)
            g.drawVerticalLine ((int) xx, body.getY(), body.getBottom());

        g.setGradientFill (juce::ColourGradient (juce::Colours::transparentBlack, body.getCentreX(), body.getCentreY(),
                                                 juce::Colour (0xff5a4520).withAlpha (0.28f), body.getX(), body.getY(), true));
        g.fillRect (body);
        g.restoreState();
    }

    g.setColour (juce::Colour (0xff9d8650));
    g.drawRoundedRectangle (body.reduced (1.0f), 22.0f, 2.5f);
    g.setColour (juce::Colours::white.withAlpha (0.25f));
    g.drawRoundedRectangle (body.reduced (5.0f), 18.0f, 1.0f);

    const auto plate = juce::Rectangle<float> (body.getCentreX() - 125.0f, body.getY() + 24.0f, 250.0f, 246.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffcb5a42), 0.0f, plate.getY(),
                                             juce::Colour (0xffa8402d), 0.0f, plate.getBottom(), false));
    g.fillRoundedRectangle (plate, 12.0f);
    g.setColour (juce::Colour (0xff6e2a1d));
    g.drawRoundedRectangle (plate, 12.0f, 2.0f);
    g.setColour (juce::Colours::white.withAlpha (0.18f));
    g.drawRoundedRectangle (plate.reduced (3.0f), 10.0f, 1.0f);

    auto drawGrille = [&] (juce::Rectangle<float> r)
    {
        g.setColour (juce::Colour (0xffe6d3a0));
        g.fillRoundedRectangle (r, 4.0f);
        g.saveState();
        g.reduceClipRegion (r.toNearestInt());

        const auto spk = juce::Rectangle<float> (195.0f, 195.0f).withCentre ({ plate.getCentreX(), r.getCentreY() });
        g.setColour (juce::Colours::black.withAlpha (0.09f));
        g.fillEllipse (spk);
        g.setColour (juce::Colours::black.withAlpha (0.28f));
        g.drawEllipse (spk, 2.0f);

        g.setColour (juce::Colour (0xff6b5428).withAlpha (0.16f));
        for (float k = -r.getHeight(); k < r.getWidth(); k += 4.0f)
        {
            g.drawLine (r.getX() + k, r.getBottom(), r.getX() + k + r.getHeight(), r.getY(), 0.8f);
            g.drawLine (r.getX() + k, r.getY(), r.getX() + k + r.getHeight(), r.getBottom(), 0.8f);
        }
        g.restoreState();

        g.setColour (juce::Colour (0xff8f2f20));
        g.drawRoundedRectangle (r, 4.0f, 2.0f);
    };

    drawGrille ({ plate.getX() + 16.0f, plate.getY() + 16.0f, 88.0f, 168.0f });
    drawGrille ({ plate.getRight() - 104.0f, plate.getY() + 16.0f, 88.0f, 168.0f });

    for (float sx : { plate.getCentreX() - 15.0f, plate.getCentreX() + 5.0f })
    {
        const auto slot = juce::Rectangle<float> (sx, plate.getY() + 16.0f, 10.0f, 168.0f);
        g.setColour (juce::Colour (0xff2c1e17));
        g.fillRoundedRectangle (slot, 4.0f);
        g.setColour (juce::Colour (0xff7a3a2b));
        g.drawRoundedRectangle (slot, 4.0f, 1.5f);
    }

    const auto np = juce::Rectangle<float> (plate.getX() + 16.0f, plate.getBottom() - 50.0f, plate.getWidth() - 32.0f, 34.0f);
    g.setColour (juce::Colour (0xfff0e2b8));
    g.fillRoundedRectangle (np, 3.0f);
    g.setColour (juce::Colour (0xffb8412c));
    for (float dy : { -4.0f, 0.0f, 4.0f })
    {
        g.drawLine (np.getX() + 8.0f, np.getCentreY() + dy, np.getX() + 52.0f, np.getCentreY() + dy, 1.2f);
        g.drawLine (np.getRight() - 52.0f, np.getCentreY() + dy, np.getRight() - 8.0f, np.getCentreY() + dy, 1.2f);
    }
    g.setFont (juce::Font (juce::FontOptions ("Segoe Script", 22.0f, juce::Font::bold)));
    g.drawText ("GitSun", np.toNearestInt(), juce::Justification::centred);

    g.setColour (juce::Colour (0xff7a6334));
    g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    g.drawText ("C H I C A G O   9", juce::Rectangle<int> ((int) body.getX(), (int) plate.getBottom() + 8, (int) body.getWidth(), 22),
                juce::Justification::centred);

    const auto cp = juce::Rectangle<float> (24.0f, 396.0f, 572.0f, 114.0f);
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.fillRoundedRectangle (cp.translated (0.0f, 4.0f), 8.0f);
    g.setColour (juce::Colour (0xff15120e));
    g.fillRoundedRectangle (cp, 8.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffb9b6ad), 0.0f, cp.getY(),
                                             juce::Colour (0xff6d6a62), 0.0f, cp.getBottom(), false));
    g.drawRoundedRectangle (cp, 8.0f, 2.5f);
    g.setColour (juce::Colour (0xff2e2a24));
    g.drawRoundedRectangle (cp.reduced (4.0f), 6.0f, 1.0f);

    g.setColour (juce::Colour (0xffd9c48a));
    g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
    auto label = [&] (juce::Component& comp, const juce::String& txt)
    {
        g.drawText (txt, comp.getBounds().withY (comp.getBottom() + 1).withHeight (16).expanded (14, 0),
                    juce::Justification::centred);
    };
    label (input,  "INPUT");
    label (gate,   "GATE");
    label (tone,   "TONE");
    label (volume, "VOLUME");
    label (sag,    "SAG");
    label (master, "MASTER");
    label (cab,    "CAB");

    g.setColour (juce::Colour (0xff6f6350));
    g.setFont (juce::Font (juce::FontOptions (9.0f, juce::Font::plain)));
    g.drawText ("GITSUN   -   MODEL CHICAGO 9   -   INSTRUMENT AMPLIFIER",
                juce::Rectangle<int> (24, 490, 572, 16), juce::Justification::centred);
}
