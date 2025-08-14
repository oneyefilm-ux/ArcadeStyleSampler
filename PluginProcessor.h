
#pragma once
#include <JuceHeader.h>
#include "SampleEngine.h"
#include "SmartFeatures.h"

class ArcadeStyleSamplerAudioProcessor : public juce::AudioProcessor,
                                         public juce::ChangeBroadcaster
{
public:
    ArcadeStyleSamplerAudioProcessor();
    ~ArcadeStyleSamplerAudioProcessor() override = default;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    //==============================================================================
    const juce::String getName() const override { return "ArcadeStyleSampler"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    //==============================================================================
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Public API
    SampleEngine& getEngine() { return engine; }
    SmartFeatures& getSmart()  { return smart; }
    juce::AudioProcessorValueTreeState& getState() { return state; }

    void loadSampleFromBuffer(const juce::AudioBuffer<float>& buffer, double sampleRate);
    void recordEnable(bool shouldRecord);

private:
    // Parameters
    juce::AudioProcessorValueTreeState state;
    juce::UndoManager undo;

    std::unique_ptr<juce::AudioFormatReaderSource> readerSource;
    juce::AudioFormatManager formatManager;

    SampleEngine engine;
    SmartFeatures smart;

    // Simple recorder
    bool isRecording = false;
    juce::AudioBuffer<float> recordBuffer;
    int recordWritePos = 0;

    juce::dsp::ProcessSpec spec { 44100.0, 512, 2 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ArcadeStyleSamplerAudioProcessor)
};
