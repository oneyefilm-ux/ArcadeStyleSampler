
#include "PluginProcessor.h"
#include "PluginEditor.h"

static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterFloat>("grainSizeMs", "Grain Size (ms)", 5.0f, 200.0f, 60.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>("grainDensity", "Grain Density", 0.1f, 50.0f, 8.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>("pitchSemis", "Pitch (semitones)", -24.0f, 24.0f, 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>("stretch", "Time Stretch", 0.5f, 2.0f, 1.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>("positionJitter", "Position Jitter", 0.0f, 1.0f, 0.2f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>("filterCutoff", "Filter Cutoff", 40.0f, 18000.0f, 12000.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>("resonance", "Resonance", 0.1f, 1.5f, 0.7f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>("reverb", "Reverb", 0.0f, 1.0f, 0.1f));
    params.push_back (std::make_unique<juce::AudioParameterBool>("record", "Record", false));
    params.push_back (std::make_unique<juce::AudioParameterInt>("selectedSlice", "Selected Slice", 0, 127, 0));
    params.push_back (std::make_unique<juce::AudioParameterBool>("autoSlice", "Auto Slice", true));

    return { params.begin(), params.end() };
}

ArcadeStyleSamplerAudioProcessor::ArcadeStyleSamplerAudioProcessor()
: AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                     .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
  state (*this, &undo, "PARAMS", createParameterLayout())
{
    formatManager.registerBasicFormats();
}

void ArcadeStyleSamplerAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = (juce::uint32) samplesPerBlock;
    spec.numChannels = (juce::uint32) getTotalNumOutputChannels();

    engine.prepare (spec);
    smart.prepare ((float) sampleRate, samplesPerBlock);
    recordBuffer.setSize (2, (int) (sampleRate * 60.0)); // up to 60s
    recordBuffer.clear();
    recordWritePos = 0;
}

bool ArcadeStyleSamplerAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void ArcadeStyleSamplerAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    // Recording
    const bool wantRec = state.getRawParameterValue("record")->load() > 0.5f;
    if (wantRec && recordWritePos + buffer.getNumSamples() < recordBuffer.getNumSamples())
    {
        for (int ch = 0; ch < juce::jmin(2, buffer.getNumChannels()); ++ch)
            recordBuffer.copyFrom (ch, recordWritePos, buffer, ch, 0, buffer.getNumSamples());
        recordWritePos += buffer.getNumSamples();
    }
    else if (wantRec && recordWritePos + buffer.getNumSamples() >= recordBuffer.getNumSamples())
    {
        // auto-stop
        const_cast<juce::RangedAudioParameter*>(state.getParameter("record"))->beginChangeGesture();
        const_cast<juce::RangedAudioParameter*>(state.getParameter("record"))->setValueNotifyingHost (0.0f);
        const_cast<juce::RangedAudioParameter*>(state.getParameter("record"))->endChangeGesture();
    }

    // If recording just ended, load it
    if (! wantRec && isRecording)
    {
        juce::AudioBuffer<float> clip;
        clip.setSize (2, recordWritePos);
        for (int ch = 0; ch < 2; ++ch)
            clip.copyFrom (ch, 0, recordBuffer, ch, 0, recordWritePos);
        loadSampleFromBuffer (clip, spec.sampleRate);
        recordWritePos = 0;
    }
    isRecording = wantRec;

    // Engine render
    engine.updateParameters (state);
    engine.render (buffer, midi);

    // Post FX (filter/reverb)
    engine.applyFX (buffer, state);
}

void ArcadeStyleSamplerAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = state.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void ArcadeStyleSamplerAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (state.state.getType()))
            state.replaceState (juce::ValueTree::fromXml (*xml));
}

void ArcadeStyleSamplerAudioProcessor::loadSampleFromBuffer(const juce::AudioBuffer<float>& buf, double sr)
{
    engine.setSample (buf, (float) sr);
    if (state.getRawParameterValue("autoSlice")->load() > 0.5f)
        engine.autoSlice();
    smart.analyse (buf, (float) sr);
    sendChangeMessage();
}

void ArcadeStyleSamplerAudioProcessor::recordEnable(bool shouldRecord)
{
    auto* p = state.getParameter("record");
    p->beginChangeGesture();
    p->setValueNotifyingHost (shouldRecord ? 1.0f : 0.0f);
    p->endChangeGesture();
}

juce::AudioProcessorEditor* ArcadeStyleSamplerAudioProcessor::createEditor()
{
    return new ArcadeStyleSamplerAudioProcessorEditor (*this);
}
