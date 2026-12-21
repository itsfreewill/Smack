#include "PluginEditor.h"

using namespace smack;

static juce::Font uiFont (float size, bool bold = false, float kerning = 0.0f)
{
    auto f = juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain));
    return kerning > 0.0f ? f.withExtraKerningFactor (kerning) : f;
}

//==============================================================================
SmackLook::SmackLook()
{
    setColour (juce::TextButton::textColourOffId, ink);
    setColour (juce::TextButton::textColourOnId, ink);
}

void SmackLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                  float start, float end, juce::Slider& s)
{
    auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
    const float d = juce::jmin (r.getWidth(), r.getHeight());
    auto c = r.withSizeKeepingCentre (d, d);

    g.setColour (juce::Colours::black.withAlpha (0.25f));
    g.fillEllipse (c.translated (0.0f, 3.0f));
    g.setColour (s.isEnabled() ? ink : ink.withAlpha (0.4f));
    g.fillEllipse (c);

    const float angle = start + pos * (end - start);
    const float rad = d * 0.5f;
    juce::Path p;
    p.addRoundedRectangle (-2.0f, -rad + 7.0f, 4.0f, rad * 0.32f, 2.0f);
    p.applyTransform (juce::AffineTransform::rotation (angle).translated (c.getCentreX(), c.getCentreY()));
    g.setColour (orange);
    g.fillPath (p);
}

void SmackLook::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                                  juce::Slider::SliderStyle, juce::Slider&)
{
    auto area = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
    const float capH = 44.0f;
    // JUCE already trims getSliderThumbRadius() off the top and bottom, so the
    // cap's centre travels exactly from area.getY() to area.getBottom().
    const float top = area.getY(), bottom = area.getBottom();
    const float cx = area.getCentreX();

    // ticks
    g.setColour (juce::Colour (0xff4A3626).withAlpha (0.55f));
    for (int i = 0; i < 9; ++i)
    {
        const float ty = top + (bottom - top) * (float) i / 8.0f;
        g.fillRect (area.getX(), ty, 16.0f, 1.0f);
        g.fillRect (area.getRight() - 16.0f, ty, 16.0f, 1.0f);
    }

    // slot and fill
    juce::Rectangle<float> slot (cx - 6.0f, top, 12.0f, bottom - top);
    g.setColour (juce::Colour (0xff0A0705));
    g.fillRoundedRectangle (slot, 6.0f);
    const float capY = pos; // centre of the cap, from JUCE
    g.setColour (orange);
    g.fillRoundedRectangle (slot.withTop (capY), 6.0f);

    // cap with glow
    juce::Rectangle<float> cap (area.getX() + 4.0f, capY - capH * 0.5f, area.getWidth() - 8.0f, capH);
    if (glow > 0.01f)
    {
        juce::DropShadow (orange.withAlpha (0.6f * glow), (int) (6 + 34 * glow), {}).drawForRectangle (g, cap.toNearestInt());
    }
    juce::DropShadow (juce::Colours::black.withAlpha (0.35f), 8, { 0, 4 }).drawForRectangle (g, cap.toNearestInt());
    g.setColour (ink);
    g.fillRoundedRectangle (cap, 4.0f);
    g.setColour (cream.withAlpha (0.18f));
    for (float gy = cap.getY() + 9.0f; gy < cap.getBottom() - 9.0f; gy += 5.0f)
        g.fillRect (cap.getX() + 18.0f, gy, cap.getWidth() - 36.0f, 2.0f);
    g.setColour (orange);
    g.fillRoundedRectangle (cap.getX() + 10.0f, cap.getCentreY() - 1.5f, cap.getWidth() - 20.0f, 3.0f, 1.5f);
}

void SmackLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();
    g.setColour (on ? orange : buttonBg);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (on ? orange : (over ? orange : edge));
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
}

void SmackLook::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setFont (getTextButtonFont (b, b.getHeight()));
    g.setColour (b.getToggleState() ? juce::Colour (0xff1A120C) : ink);
    g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
}

int SmackLook::getSliderThumbRadius (juce::Slider& s)
{
    return s.isVertical() ? 22 : LookAndFeel_V4::getSliderThumbRadius (s);
}

juce::Font SmackLook::getTextButtonFont (juce::TextButton&, int) { return uiFont (14.0f, true); }

//==============================================================================
SmackEditor::SmackEditor (SmackProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&look);

    drive.setSliderStyle (juce::Slider::LinearVertical);
    drive.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    drive.setMouseDragSensitivity (300);
    drive.setDoubleClickReturnValue (true, 6.0);
    drive.setSliderSnapsToMousePosition (true);
    addAndMakeVisible (drive);
    driveAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "drive", drive);

