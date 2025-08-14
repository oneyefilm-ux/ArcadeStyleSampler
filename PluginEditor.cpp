
#include "PluginEditor.h"
#include "WaveformComponent.h"

ArcadeStyleSamplerAudioProcessorEditor::ArcadeStyleSamplerAudioProcessorEditor (ArcadeStyleSamplerAudioProcessor& p)
: AudioProcessorEditor (&p), processor (p), state (p.getState())
{
    setSize (900, 520);

    addAndMakeVisible (recordButton);
    recAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(state, "record", recordButton);

    auto makeRot = [this](juce::Slider& s, const juce::String& id, const juce::String& name)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 18);
        addAndMakeVisible (s);
        return std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(state, id, s);
    };

    gsAtt   = makeRot (grainSize, "grainSizeMs", "Grain").release();
    denAtt  = makeRot (density,   "grainDensity", "Density").release();
    pitAtt  = makeRot (pitch,     "pitchSemis", "Pitch").release();
    strAtt  = makeRot (stretch,   "stretch", "Stretch").release();
    jitAtt  = makeRot (jitter,    "positionJitter", "Jitter").release();
    cutAtt  = makeRot (cutoff,    "filterCutoff", "Cutoff").release();
    resAtt  = makeRot (reso,      "resonance", "Reso").release();
    revAtt  = makeRot (reverb,    "reverb", "Reverb").release();

    addAndMakeVisible (autoSlice);
    autoSliceAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(state, "autoSlice", autoSlice);

    addAndMakeVisible (keyLabel);
    addAndMakeVisible (bpmLabel);
    addAndMakeVisible (tagsLabel);
    keyLabel.setText ("Key: —", juce::dontSendNotification);
    bpmLabel.setText ("BPM: —", juce::dontSendNotification);
    tagsLabel.setText ("Tags: —", juce::dontSendNotification);

    startTimerHz (10);
}

void ArcadeStyleSamplerAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black);
    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (16.0f));
    g.drawText ("Arcade-Style Sampler", 10, 10, 300, 20, juce::Justification::left);

    // Primitive waveform
    auto& engine = processor.getEngine();
    auto w = getLocalBounds().toFloat().reduced (10, 60);
    g.setColour (juce::Colours::darkgrey);
    g.drawRect (w.toNearestInt());
    g.reduceClipRegion (w.toNearestInt());
    auto buffer = engine.getSampleView();
    if (buffer.getNumSamples() > 0)
    {
        const int steps = (int) w.getWidth();
        g.setColour (juce::Colours::skyblue);
        for (int x = 0; x < steps; ++x)
        {
            int idx = juce::jmap (x, 0, steps-1, 0, buffer.getNumSamples()-1);
            float v = buffer.getSample (0, idx);
            float y = juce::jmap (v, -1.0f, 1.0f, w.getBottom(), w.getY());
            g.drawVerticalLine ((int) (w.getX() + x), y, w.getBottom());
        }

        // Slice markers
        g.setColour (juce::Colours::orange);
        for (auto s : engine.getSlices())
        {
            float px = w.getX() + (w.getWidth() * (float) s / (float) buffer.getNumSamples());
            g.drawLine (px, w.getY(), px, w.getBottom(), 1.0f);
        }
    }
}

void ArcadeStyleSamplerAudioProcessorEditor::resized()
{
    auto r = getLocalBounds().reduced (12);
    auto top = r.removeFromTop (36);
    recordButton.setBounds (top.removeFromLeft(80));
    autoSlice.setBounds (top.removeFromLeft(120));

    auto meters = r.removeFromBottom (120);
    auto col = meters.removeFromLeft (r.getWidth()/2);
    grainSize.setBounds (col.removeFromLeft(120)); density.setBounds (col.removeFromLeft(120));
    pitch.setBounds (col.removeFromLeft(120)); stretch.setBounds (col.removeFromLeft(120));
    jitter.setBounds (col.removeFromLeft(120));

    cutoff.setBounds (meters.removeFromLeft(120)); reso.setBounds (meters.removeFromLeft(120));
    reverb.setBounds (meters.removeFromLeft(120));

    auto info = r.removeFromBottom (20);
    keyLabel.setBounds (info.removeFromLeft(150));
    bpmLabel.setBounds (info.removeFromLeft(150));
    tagsLabel.setBounds (info);
}

void ArcadeStyleSamplerAudioProcessorEditor::filesDropped (const juce::StringArray& files, int, int)
{
    if (files.isEmpty()) return;
    juce::File f (files[0]);
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (f));
    if (r)
    {
        juce::AudioBuffer<float> buf ((int) r->numChannels, (int) r->lengthInSamples);
        r->read (&buf, 0, (int) r->lengthInSamples, 0, true, true);
        processor.loadSampleFromBuffer (buf, r->sampleRate);
    }
}

void ArcadeStyleSamplerAudioProcessorEditor::timerCallback()
{
    auto info = processor.getSmart().getLastInfo();
    keyLabel.setText ("Key: " + info.key, juce::dontSendNotification);
    bpmLabel.setText ("BPM: " + juce::String (info.bpm, 1), juce::dontSendNotification);
    tagsLabel.setText ("Tags: " + info.tags, juce::dontSendNotification);
    repaint();
}
