
#pragma once
#include <JuceHeader.h>

struct SmartInfo
{
    juce::String key = "—";
    float bpm = 0.0f;
    juce::String tags = "—";
};

class SmartFeatures
{
public:
    void prepare (float sr, int blockSize) { sampleRate = sr; (void) blockSize; }
    void analyse (const juce::AudioBuffer<float>& audio, float sr);

    SmartInfo getLastInfo() const { return last; }

private:
    float sampleRate = 44100.0f;
    SmartInfo last;

    float estimateBPM (const juce::AudioBuffer<float>& audio, float sr);
    juce::String estimateKey (const juce::AudioBuffer<float>& audio, float sr);
    juce::String makeTags (const juce::AudioBuffer<float>& audio, float sr);
};
