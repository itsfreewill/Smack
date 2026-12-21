#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>

// One column of the scrolling waveform: the driven input and the clipped output
// over a short stretch of audio. The editor draws the gap between them as "shaved".
struct WaveColumn
{
    float preMax = 0, preMin = 0, postMax = 0, postMin = 0;
};

class SmackProcessor : public juce::AudioProcessor
{
public:
    SmackProcessor();
    ~SmackProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Smack"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // The clip curve, shared with the editor so the sound and the drawing always match.
    // mode: 0 hard, 1 soft, 2 tube.
    static float shape (float x, float knee, float sat, int mode) noexcept;

    void applyPreset (int index); // 0 Gentle, 1 Smack, 2 Crushed

    juce::AudioProcessorValueTreeState apvts;

    // Read by the editor.
    std::atomic<float> meterPrePeak { 0.0f }, meterPostPeak { 0.0f }, meterOutPeak { 0.0f };
    juce::AbstractFifo waveFifo { 2048 };
    std::array<WaveColumn, 2048> waveData {};

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void updateOversampling (int choice);
    void pushColumn (const WaveColumn&);

    std::array<std::unique_ptr<juce::dsp::Oversampling<float>>, 2> oversamplers; // 2x, 4x
    int currentOs = -1;
    juce::dsp::DryWetMixer<float> dryWet { 4096 };
    juce::SmoothedValue<float> driveGain, ceilGain, outGain;
    juce::AudioBuffer<float> preCopy;

    int samplesPerColumn = 184, columnCount = 0;
    WaveColumn column;

    std::atomic<float>* pDrive = nullptr;
    std::atomic<float>* pSat = nullptr;
    std::atomic<float>* pKnee = nullptr;
    std::atomic<float>* pCeil = nullptr;
    std::atomic<float>* pMix = nullptr;
    std::atomic<float>* pOut = nullptr;
    std::atomic<float>* pMode = nullptr;
    std::atomic<float>* pOs = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SmackProcessor)
};
