#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

using APVTS = juce::AudioProcessorValueTreeState;

SmackProcessor::SmackProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "SmackState", createLayout())
{
    pDrive = apvts.getRawParameterValue ("drive");
    pSat   = apvts.getRawParameterValue ("sat");
    pKnee  = apvts.getRawParameterValue ("knee");
    pCeil  = apvts.getRawParameterValue ("ceiling");
    pMix   = apvts.getRawParameterValue ("mix");
    pOut   = apvts.getRawParameterValue ("output");
    pMode  = apvts.getRawParameterValue ("shape");
    pOs    = apvts.getRawParameterValue ("oversampling");
}

APVTS::ParameterLayout SmackProcessor::createLayout()
{
    using namespace juce;
    APVTS::ParameterLayout l;
    auto db = [] (float v, int) { return (v >= 0 ? "+" : "") + String (v, 1) + " dB"; };
    auto pct = [] (float v, int) { return String (roundToInt (v * 100.0f)) + "%"; };

    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "drive", 1 }, "Drive",
               NormalisableRange<float> (0.0f, 24.0f, 0.1f), 6.0f,
               AudioParameterFloatAttributes().withStringFromValueFunction (db).withLabel ("dB")));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "sat", 1 }, "Saturation",
               NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.0f,
               AudioParameterFloatAttributes().withStringFromValueFunction (pct)));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "knee", 1 }, "Soft",
               NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.5f,
               AudioParameterFloatAttributes().withStringFromValueFunction (pct)));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ceiling", 1 }, "Ceiling",
               NormalisableRange<float> (-6.0f, 0.0f, 0.1f), -0.3f,
               AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " dB"; }).withLabel ("dB")));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 }, "Mix",
               NormalisableRange<float> (0.0f, 1.0f, 0.01f), 1.0f,
               AudioParameterFloatAttributes().withStringFromValueFunction (pct)));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "output", 1 }, "Output",
               NormalisableRange<float> (-12.0f, 6.0f, 0.1f), 0.0f,
               AudioParameterFloatAttributes().withStringFromValueFunction (db).withLabel ("dB")));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "shape", 1 }, "Clip shape",
               StringArray { "Hard", "Soft", "Tube" }, 1));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "oversampling", 1 }, "Oversampling",
               StringArray { "Off", "2x", "4x" }, 2));
    return l;
}

// Same curve as the browser version of Smack.
float SmackProcessor::shape (float x, float knee, float sat, int mode) noexcept
{
    const float sg = x < 0.0f ? -1.0f : 1.0f;
    float a = std::abs (x);
    if (a > 4.0f) a = 4.0f; // the browser curve stops at +/-4

    if (sat > 0.0f && a <= 1.0f)
        a = (1.0f - sat) * a + sat * std::tanh (1.5f * a) / std::tanh (1.5f);

    if (mode == 0)
        return sg * std::min (a, 1.0f);

    float k = knee;
    if (mode == 2 && x < 0.0f)
        k = std::min (1.0f, k + 0.35f); // tube: the negative side bends earlier

    const float t = 1.0f - k * 0.75f;
    if (a <= t || k <= 0.0f)
        return sg * std::min (a, 1.0f);

    return sg * std::min (1.0f, t + (1.0f - t) * std::tanh ((a - t) / (1.0f - t)));
}

bool SmackProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return out == layouts.getMainInputChannelSet();
}

void SmackProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const auto channels = (size_t) juce::jmax (1, getTotalNumOutputChannels());
    using OS = juce::dsp::Oversampling<float>;
    oversamplers[0] = std::make_unique<OS> (channels, 1, OS::filterHalfBandPolyphaseIIR, true, true);
    oversamplers[1] = std::make_unique<OS> (channels, 2, OS::filterHalfBandPolyphaseIIR, true, true);
    for (auto& o : oversamplers)
        o->initProcessing ((size_t) samplesPerBlock);

