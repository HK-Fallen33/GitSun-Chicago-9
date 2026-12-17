#include "PluginEditor.h"

//==============================================================================
void AmpLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                       float sliderPos, float startAngle, float endAngle, juce::Slider&)
{
    const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (4.0f);
    const float r  = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto  c  = bounds.getCentre();
    const float kr = r - 8.0f;
    const float angle = startAngle + sliderPos * (endAngle - startAngle);

    auto polar = [&] (float a, float rad)
    {
        return juce::Point<float> (c.x + rad * std::sin (a), c.y - rad * std::cos (a));
    };

    // Graduations 0 à 10 sur le panneau
    g.setColour (juce::Colour (0xffd9c48a));
    for (int i = 0; i <= 10; ++i)
    {
        const auto p = polar (startAngle + (float) i / 10.0f * (endAngle - startAngle), r - 1.5f);
        const float d = (i % 5 == 0) ? 3.4f : 2.0f;
        g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (p));
    }

    // Ombre portée
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (juce::Rectangle<float> (kr * 2.0f + 4.0f, kr * 2.0f + 4.0f).withCentre (c.translated (1.5f, 2.5f)));

    // Jupe sombre
    g.setColour (juce::Colour (0xff4a3a22));
    g.fillEllipse (juce::Rectangle<float> (kr * 2.0f + 3.0f, kr * 2.0f + 3.0f).withCentre (c));

    // Corps en bakélite ivoire
    juce::ColourGradient grad (juce::Colour (0xfff6e9c8), c.x - kr * 0.4f, c.y - kr * 0.5f,
                               juce::Colour (0xffb59a5a), c.x + kr * 0.8f, c.y + kr * 0.9f, true);
    g.setGradientFill (grad);
    g.fillEllipse (juce::Rectangle<float> (kr * 2.0f, kr * 2.0f).withCentre (c));

    // Repère
    g.setColour (juce::Colour (0xff3a2a18));
    g.drawLine (juce::Line<float> (polar (angle, kr * 0.2f), polar (angle, kr * 0.88f)), 3.2f);
}

void AmpLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& btn, bool, bool)
{
    const auto b = btn.getLocalBounds().toFloat();
    const auto c = b.getCentre();
    const bool on = btn.getToggleState();

    // Voyant à gemme rouge
    const auto lamp = juce::Rectangle<float> (10.0f, 10.0f).withCentre ({ c.x, b.getY() + 9.0f });
    if (on)
    {
        g.setColour (juce::Colour (0x55ff5a3c));
        g.fillEllipse (lamp.expanded (5.0f));
    }
    g.setColour (on ? juce::Colour (0xffff6a48) : juce::Colour (0xff4a1c14));
    g.fillEllipse (lamp);
    g.setColour (juce::Colour (0xff9b9890));
    g.drawEllipse (lamp, 1.5f);

    // Embase chromée
    const auto base = juce::Point<float> (c.x, c.y + 8.0f);
    g.setColour (juce::Colour (0xff6d6a62));
    g.fillEllipse (juce::Rectangle<float> (26.0f, 26.0f).withCentre (base));
    g.setColour (juce::Colour (0xffbdb9ae));
    g.fillEllipse (juce::Rectangle<float> (22.0f, 22.0f).withCentre (base));

    // Levier
    const auto tip = juce::Point<float> (base.x, base.y + (on ? -19.0f : 19.0f));
    g.setColour (juce::Colour (0xffd7d4cb));
    g.drawLine (juce::Line<float> (base, tip), 5.0f);
    g.fillEllipse (juce::Rectangle<float> (10.0f, 10.0f).withCentre (tip));
    g.setColour (juce::Colour (0xff7d7a72));
    g.drawEllipse (juce::Rectangle<float> (10.0f, 10.0f).withCentre (tip), 1.0f);
}

//==============================================================================
Chicago9Editor::Chicago9Editor (Chicago9Processor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setupKnob (input);
    setupKnob (volume);
    setupKnob (sag);
    setupKnob (master);

    cab.setLookAndFeel (&laf);
    addAndMakeVisible (cab);

    inputAtt  = std::make_unique<SliderAttachment> (proc.apvts, "input",  input);
    volumeAtt = std::make_unique<SliderAttachment> (proc.apvts, "volume", volume);
    sagAtt    = std::make_unique<SliderAttachment> (proc.apvts, "sag",    sag);
    masterAtt = std::make_unique<SliderAttachment> (proc.apvts, "master", master);
    cabAtt    = std::make_unique<ButtonAttachment> (proc.apvts, "cab",    cab);

    setSize (560, 500);
}

Chicago9Editor::~Chicago9Editor()
{
    input.setLookAndFeel (nullptr);
    volume.setLookAndFeel (nullptr);
    sag.setLookAndFeel (nullptr);
    master.setLookAndFeel (nullptr);
    cab.setLookAndFeel (nullptr);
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
    const auto panel = juce::Rectangle<int> (40, 372, 480, 108).reduced (10, 8);
    const int colW = panel.getWidth() / 5;

    juce::Component* items[5] = { &input, &volume, &sag, &master, &cab };
    for (int i = 0; i < 5; ++i)
    {
        const juce::Rectangle<int> col (panel.getX() + i * colW, panel.getY(), colW, 64);
        items[i]->setBounds (col.withSizeKeepingCentre (64, 64));
    }
}

//==============================================================================
void Chicago9Editor::paint (juce::Graphics& g)
{
    // Fond sombre pour faire ressortir l'ampli
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a332c), 0.0f, 0.0f,
                                             juce::Colour (0xff1d1915), 0.0f, (float) getHeight(), false));
    g.fillAll();

    const auto body = juce::Rectangle<float> (40.0f, 56.0f, 480.0f, 296.0f);

    // Poignée
    juce::Path handle;
    handle.startNewSubPath (200.0f, 54.0f);
    handle.quadraticTo (280.0f, 0.0f, 360.0f, 54.0f);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.strokePath (handle, juce::PathStrokeType (7.0f), juce::AffineTransform::translation (0.0f, 3.0f));
    g.setColour (juce::Colour (0xffcdb272));
    g.strokePath (handle, juce::PathStrokeType (6.0f));
    g.setColour (juce::Colour (0xff8a7442));
    g.strokePath (handle, juce::PathStrokeType (1.5f));
    g.setColour (juce::Colour (0xff8c8a84));
    g.fillRoundedRectangle (188.0f, 49.0f, 24.0f, 8.0f, 2.0f);
    g.fillRoundedRectangle (348.0f, 49.0f, 24.0f, 8.0f, 2.0f);

    // Ombre et caisse recouverte de toile crème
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

        // Trame de la toile
        g.setColour (juce::Colour (0xff6b5428).withAlpha (0.05f));
        for (float yy = body.getY(); yy < body.getBottom(); yy += 3.0f)
            g.drawHorizontalLine ((int) yy, body.getX(), body.getRight());
        for (float xx = body.getX(); xx < body.getRight(); xx += 3.0f)
            g.drawVerticalLine ((int) xx, body.getY(), body.getBottom());

        // Vieillissement : bords plus sombres
        g.setGradientFill (juce::ColourGradient (juce::Colours::transparentBlack, body.getCentreX(), body.getCentreY(),
                                                 juce::Colour (0xff5a4520).withAlpha (0.28f), body.getX(), body.getY(), true));
        g.fillRect (body);
        g.restoreState();
    }

    g.setColour (juce::Colour (0xff9d8650));
    g.drawRoundedRectangle (body.reduced (1.0f), 22.0f, 2.5f);
    g.setColour (juce::Colours::white.withAlpha (0.25f));
    g.drawRoundedRectangle (body.reduced (5.0f), 18.0f, 1.0f);

    // Plaque rouge-corail
    const auto plate = juce::Rectangle<float> (body.getCentreX() - 120.0f, body.getY() + 22.0f, 240.0f, 236.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffcb5a42), 0.0f, plate.getY(),
                                             juce::Colour (0xffa8402d), 0.0f, plate.getBottom(), false));
    g.fillRoundedRectangle (plate, 12.0f);
    g.setColour (juce::Colour (0xff6e2a1d));
    g.drawRoundedRectangle (plate, 12.0f, 2.0f);
    g.setColour (juce::Colours::white.withAlpha (0.18f));
    g.drawRoundedRectangle (plate.reduced (3.0f), 10.0f, 1.0f);

    // Grilles en tissu + fentes verticales
    auto drawGrille = [&] (juce::Rectangle<float> r)
    {
        g.setColour (juce::Colour (0xffe6d3a0));
        g.fillRoundedRectangle (r, 4.0f);

        g.saveState();
        g.reduceClipRegion (r.toNearestInt());

        // Cône du haut-parleur qu'on devine derrière le tissu
        const auto spk = juce::Rectangle<float> (190.0f, 190.0f).withCentre ({ plate.getCentreX(), r.getCentreY() });
        g.setColour (juce::Colours::black.withAlpha (0.09f));
        g.fillEllipse (spk);
        g.setColour (juce::Colours::black.withAlpha (0.28f));
        g.drawEllipse (spk, 2.0f);

        // Quadrillage du tissu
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

    const auto left  = juce::Rectangle<float> (plate.getX() + 16.0f, plate.getY() + 16.0f, 84.0f, 160.0f);
    const auto right = juce::Rectangle<float> (plate.getRight() - 100.0f, plate.getY() + 16.0f, 84.0f, 160.0f);
    drawGrille (left);
    drawGrille (right);

    for (float sx : { plate.getCentreX() - 15.0f, plate.getCentreX() + 5.0f })
    {
        const auto slot = juce::Rectangle<float> (sx, plate.getY() + 16.0f, 10.0f, 160.0f);
        g.setColour (juce::Colour (0xff2c1e17));
        g.fillRoundedRectangle (slot, 4.0f);
        g.setColour (juce::Colour (0xff7a3a2b));
        g.drawRoundedRectangle (slot, 4.0f, 1.5f);
    }

    // Plaquette du nom
    const auto np = juce::Rectangle<float> (plate.getX() + 16.0f, plate.getBottom() - 50.0f, plate.getWidth() - 32.0f, 34.0f);
    g.setColour (juce::Colour (0xfff0e2b8));
    g.fillRoundedRectangle (np, 3.0f);
    g.setColour (juce::Colour (0xffb8412c));
    for (float dy : { -4.0f, 0.0f, 4.0f })
    {
        g.drawLine (np.getX() + 8.0f,  np.getCentreY() + dy, np.getX() + 52.0f,  np.getCentreY() + dy, 1.2f);
        g.drawLine (np.getRight() - 52.0f, np.getCentreY() + dy, np.getRight() - 8.0f, np.getCentreY() + dy, 1.2f);
    }
    g.setFont (juce::Font (juce::FontOptions ("Segoe Script", 22.0f, juce::Font::bold)));
    g.drawText ("GitSun", np.toNearestInt(), juce::Justification::centred);

    // Vis aux coins de la plaque
    g.setColour (juce::Colour (0xff8c8a84));
    for (auto p : { juce::Point<float> (plate.getX() + 7.0f, plate.getY() + 7.0f),
                    juce::Point<float> (plate.getRight() - 7.0f, plate.getY() + 7.0f),
                    juce::Point<float> (plate.getX() + 7.0f, plate.getBottom() - 7.0f),
                    juce::Point<float> (plate.getRight() - 7.0f, plate.getBottom() - 7.0f) })
        g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre (p));

    // Nom du modèle sous la plaque
    g.setColour (juce::Colour (0xff7a6334));
    g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    g.drawText ("C H I C A G O   9", juce::Rectangle<int> ((int) body.getX(), (int) plate.getBottom() + 6, (int) body.getWidth(), 22),
                juce::Justification::centred);

    // Panneau de commandes noir (comme au dos de l'ampli)
    const auto cp = juce::Rectangle<float> (40.0f, 372.0f, 480.0f, 108.0f);
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.fillRoundedRectangle (cp.translated (0.0f, 4.0f), 8.0f);
    g.setColour (juce::Colour (0xff15120e));
    g.fillRoundedRectangle (cp, 8.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffb9b6ad), 0.0f, cp.getY(),
                                             juce::Colour (0xff6d6a62), 0.0f, cp.getBottom(), false));
    g.drawRoundedRectangle (cp, 8.0f, 2.5f);
    g.setColour (juce::Colour (0xff2e2a24));
    g.drawRoundedRectangle (cp.reduced (4.0f), 6.0f, 1.0f);

    // Légendes
    g.setColour (juce::Colour (0xffd9c48a));
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    auto label = [&] (juce::Component& comp, const juce::String& txt)
    {
        g.drawText (txt, comp.getBounds().withY (comp.getBottom() - 2).withHeight (16).expanded (14, 0),
                    juce::Justification::centred);
    };
    label (input,  "INPUT");
    label (volume, "VOLUME");
    label (sag,    "SAG");
    label (master, "MASTER");
    label (cab,    "CAB");

    g.setColour (juce::Colour (0xff6f6350));
    g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::plain)));
    g.drawText ("GITSUN   -   MODEL CHICAGO 9   -   INSTRUMENT AMPLIFIER",
                juce::Rectangle<int> (40, 460, 480, 16), juce::Justification::centred);
}
