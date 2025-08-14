
#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class ArcadeStyleSamplerAudioProcessorEditor : public juce::AudioProcessorEditor,
                                               private juce::FileDragAndDropTarget,
                                               private juce::Timer
{
public:
    ArcadeStyleSamplerAudioProcessorEditor (ArcadeStyleSamplerAudioProcessor&);
    ~ArcadeStyleSamplerAudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    bool isInterestedInFileDrag (const juce::StringArray& files) override { return true; }
    void filesDropped (const juce::StringArray& files, int, int) override;
    void timerCallback() override;

    ArcadeStyleSamplerAudioProcessor& processor;
    juce::AudioProcessorValueTreeState& state;

    juce::TextButton recordButton { "● Rec" };
    juce::Slider grainSize, density, pitch, stretch, jitter, cutoff, reso, reverb;
    juce::ToggleButton autoSlice { "Auto Slice" };
    juce::Label keyLabel, bpmLabel, tagsLabel;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> recAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gsAtt, denAtt, pitAtt, strAtt, jitAtt, cutAtt, resAtt, revAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> autoSliceAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ArcadeStyleSamplerAudioProcessorEditor)
};
