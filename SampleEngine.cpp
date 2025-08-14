
#include "SampleEngine.h"

void SampleEngine::prepare (const juce::dsp::ProcessSpec& spec)
{
    sampleRate = (float) spec.sampleRate;
    juce::dsp::ProcessSpec s = spec;
    lp.reset(); lp.prepare (s);
    reverb.reset(); reverb.prepare (s);

    juce::dsp::IIR::Coefficients<float>::Ptr coefs = juce::dsp::IIR::Coefficients<float>::makeLowPass (spec.sampleRate, 12000.0, 0.7);
    *lp.state = *coefs;
}

void SampleEngine::setSample (const juce::AudioBuffer<float>& buf, float sr)
{
    sample = buf;
    sampleRate = sr;
    slices.clear();
    slices.push_back (0);
    slices.push_back (sample.getNumSamples());
}

void SampleEngine::autoSlice()
{
    slices.clear();
    slices.push_back (0);
    auto onsets = onset.detect (sample, (int) sampleRate);
    for (auto s : onsets) slices.push_back (s);
    slices.push_back (sample.getNumSamples());
    std::sort (slices.begin(), slices.end());
    slices.erase (std::unique (slices.begin(), slices.end()), slices.end());
}

void SampleEngine::updateParameters (juce::AudioProcessorValueTreeState& state)
{
    grainMs = state.getRawParameterValue("grainSizeMs")->load();
    density = state.getRawParameterValue("grainDensity")->load();
    pitchSemis = state.getRawParameterValue("pitchSemis")->load();
    stretch = state.getRawParameterValue("stretch")->load();
    jitter = state.getRawParameterValue("positionJitter")->load();
    filterCutoff = state.getRawParameterValue("filterCutoff")->load();
    resonance = state.getRawParameterValue("resonance")->load();
    reverbAmt = state.getRawParameterValue("reverb")->load();

    auto coefs = juce::dsp::IIR::Coefficients<float>::makeLowPass (sampleRate, filterCutoff, resonance);
    *lp.state = *coefs;
}

void SampleEngine::noteOn (int midiNote, float velocity)
{
    int sliceIdx = (midiNote - 36); // C2.. maps to slices
    sliceIdx = juce::jlimit (0, (int) slices.size()-2, sliceIdx);
    int start = slices[sliceIdx];
    // find free voice
    for (auto& v : voices)
    {
        if (! v.active)
        {
            v.active = true;
            v.sliceIndex = sliceIdx;
            v.position = (float) start;
            v.vel = velocity;
            v.gain = 0.8f;
            v.pitchRatio = std::pow (2.0f, pitchSemis / 12.0f);
            break;
        }
    }
}

void SampleEngine::noteOff (int midiNote)
{
    int sliceIdx = (midiNote - 36);
    for (auto& v : voices)
        if (v.active && v.sliceIndex == sliceIdx) v.active = false;
}

void SampleEngine::render (juce::AudioBuffer<float>& out, juce::MidiBuffer& midi)
{
    out.clear();

    for (const auto metadata : midi)
    {
        const auto msg = metadata.getMessage();
        if (msg.isNoteOn())  noteOn (msg.getNoteNumber(), msg.getFloatVelocity());
        if (msg.isNoteOff()) noteOff (msg.getNoteNumber());
    }

    if (sample.getNumSamples() == 0) return;

    const int numSamples = out.getNumSamples();
    const int numCh = out.getNumChannels();

    const int grainSamples = (int) (grainMs * 0.001f * sampleRate);
    const float hop = juce::jlimit (1.0f, 2048.0f, sampleRate / juce::jmax (1.0f, density));

    for (auto& v : voices)
    {
        if (! v.active) continue;
        float pos = v.position.load();
        float step = stretch; // time-stretch factor
        float pitch = v.pitchRatio;

        for (int n = 0; n < numSamples; ++n)
        {
            int iPos = (int) pos;
            if (iPos + 2 >= sample.getNumSamples())
            {
                v.active = false; break;
            }

            // Hann window grain envelope (looping within slice length)
            int sliceStart = slices[v.sliceIndex];
            int sliceEnd   = slices[v.sliceIndex + 1];
            int sliceLen = juce::jmax (1, sliceEnd - sliceStart);
            int local = (iPos - sliceStart) % juce::jmax(1, grainSamples);
            float env = 0.5f * (1.0f - std::cos (2.0f * juce::MathConstants<float>::pi * (float) local / (float) juce::jmax(1, grainSamples-1)));

            float sL = sample.getSample (0, iPos);
            float sR = sample.getNumChannels() > 1 ? sample.getSample (1, iPos) : sL;

            for (int ch = 0; ch < numCh; ++ch)
            {
                float s = (ch == 0 ? sL : sR) * env * v.gain;
                out.addSample (ch, n, s);
            }

            pos += step * pitch;
            if (pos >= sliceEnd)
                pos = (float) sliceStart + juce::Random::getSystemRandom().nextFloat() * jitter * (float) sliceLen;
        }
        v.position.store (pos);
    }
}

void SampleEngine::applyFX (juce::AudioBuffer<float>& buffer, juce::AudioProcessorValueTreeState&)
{
    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> ctx (block);
    lp.process (ctx);

    juce::dsp::Reverb::Parameters rp;
    rp.roomSize = 0.4f;
    rp.wetLevel = juce::jlimit (0.0f, 1.0f, reverbAmt);
    reverb.setParameters (rp);
    reverb.process (ctx);
}
