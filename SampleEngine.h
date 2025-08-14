
#pragma once
#include <JuceHeader.h>
#include "OnsetDetector.h"

struct GranularVoice
{
    std::atomic<float> position = 0.0f; // in samples
    float vel = 1.0f;
    float gain = 1.0f;
    int sliceIndex = 0;
    bool active = false;
    float pitchRatio = 1.0f;
};

class SampleEngine
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec);
    void setSample (const juce::AudioBuffer<float>& buf, float sampleRate);
    void autoSlice();

    void updateParameters (juce::AudioProcessorValueTreeState& state);
    void render (juce::AudioBuffer<float>& out, juce::MidiBuffer& midi);
    void applyFX (juce::AudioBuffer<float>& buffer, juce::AudioProcessorValueTreeState& state);

    juce::AudioBuffer<float>& getSampleView() { return sample; }
    const std::vector<int>& getSlices() const { return slices; }

private:
    juce::AudioBuffer<float> sample;
    float sampleRate = 44100.0f;
    std::vector<int> slices { 0 };
    OnsetDetector onset;

    // Params cached
    float grainMs = 60.0f, density = 8.0f, pitchSemis = 0.0f, stretch = 1.0f, jitter = 0.2f;
    float filterCutoff = 12000.0f, resonance = 0.7f, reverbAmt = 0.1f;

    // Simple poly
    static constexpr int maxVoices = 16;
    GranularVoice voices[maxVoices];

    // Simple FX
    juce::dsp::IIR::Filter<float> lp;
    juce::dsp::Reverb reverb;

    void noteOn (int midiNote, float velocity);
    void noteOff (int midiNote);
};
