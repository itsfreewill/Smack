#pragma once

#include "PluginProcessor.h"
#include <deque>

namespace smack
{
    // Colours from the Smack page.
    const juce::Colour panel     { 0xffE3D3B1 };
    const juce::Colour panelEdge { 0xffCDBB94 };
    const juce::Colour ink       { 0xff2A1F14 };
    const juce::Colour mute      { 0xff6B5841 };
    const juce::Colour edge      { 0xffB9A37C };
    const juce::Colour buttonBg  { 0xffEFE4CB };
    const juce::Colour orange    { 0xffD9661F };
    const juce::Colour rust      { 0xffC9602F };
    const juce::Colour green     { 0xff2F5139 };
    const juce::Colour ledGreen  { 0xff5E9B6C };
    const juce::Colour mustard   { 0xffD6AA3E };
    const juce::Colour scopeBg   { 0xff1C1611 };
    const juce::Colour cream     { 0xffF1E7D8 };
    const juce::Colour darkBar   { 0xff0C0907 };
    const juce::Colour ledOff    { 0xff2E2219 };
}

class SmackLook : public juce::LookAndFeel_V4
{
public:
    SmackLook();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float start, float end, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float min, float max,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override;
    int getSliderThumbRadius (juce::Slider&) override;

    float glow = 0.0f; // 0..1, how hard the fader cap glows
};

class SmackEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SmackEditor (SmackProcessor&);
    ~SmackEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setChoice (const char* id, int index);
    int getChoice (const char* id) const;
    void drawScope (juce::Graphics&, juce::Rectangle<float>);

    SmackProcessor& proc;
    SmackLook look;

    juce::Slider drive;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> driveAtt;

    struct Knob
    {
        juce::Slider slider;
        juce::String name;
        juce::String paramId;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    };
    std::array<Knob, 5> knobs;

    juce::TextButton presetButtons[3];
    juce::TextButton shapeButtons[3];
    juce::TextButton osButtons[3];

    std::deque<WaveColumn> history;
    float grHold = 0.0f, outDb = -100.0f;

    juce::Rectangle<int> faderArea, ledArea, scopeArea, knobStrip;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SmackEditor)
};
