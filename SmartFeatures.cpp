
#include "SmartFeatures.h"

static void makeMono (const juce::AudioBuffer<float>& in, juce::AudioBuffer<float>& out)
{
    const int N = in.getNumSamples();
    out.setSize (1, N);
    out.clear();
    for (int i = 0; i < N; ++i)
    {
        float s = 0.0f;
        for (int ch = 0; ch < in.getNumChannels(); ++ch) s += in.getSample (ch, i);
        out.setSample (0, i, s / (float) juce::jmax (1, in.getNumChannels()));
    }
}

void SmartFeatures::analyse (const juce::AudioBuffer<float>& audio, float sr)
{
    sampleRate = sr;
    last.bpm = estimateBPM (audio, sr);
    last.key = estimateKey (audio, sr);
    last.tags = makeTags (audio, sr);
}

float SmartFeatures::estimateBPM (const juce::AudioBuffer<float>& audio, float sr)
{
    juce::AudioBuffer<float> mono;
    makeMono (audio, mono);
    const int N = mono.getNumSamples();
    if (N < 2048) return 0.0f;

    // Simple energy envelope
    const int hop = 256, win = 1024;
    std::vector<float> env;
    env.reserve (N / hop + 1);
    for (int start = 0; start + win < N; start += hop)
    {
        float sum = 0.0f;
        for (int i = 0; i < win; ++i)
        {
            float s = mono.getSample (0, start + i);
            sum += std::abs (s);
        }
        env.push_back (sum / (float) win);
    }

    // Autocorrelation
    int M = (int) env.size();
    float bestLag = 0;
    float bestVal = 0;
    for (int lag = 10; lag < 200; ++lag) // ~30-300 BPM (with hop)
    {
        float acc = 0.0f;
        for (int i = 0; i + lag < M; ++i)
            acc += env[i] * env[i+lag];
        if (acc > bestVal) { bestVal = acc; bestLag = (float) lag; }
    }

    float secondsPerHop = (float) hop / sr;
    float period = bestLag * secondsPerHop;
    float bpm = period > 0.0f ? 60.0f / period : 0.0f;

    // Fold to [60..180]
    while (bpm < 60.0f) bpm *= 2.0f;
    while (bpm > 180.0f) bpm *= 0.5f;
    return bpm;
}

juce::String SmartFeatures::estimateKey (const juce::AudioBuffer<float>& audio, float sr)
{
    juce::AudioBuffer<float> mono;
    makeMono (audio, mono);
    const int N = mono.getNumSamples();
    if (N < 2048) return "—";

    // Very rough pitch class profile via FFT peaks
    const int win = 4096;
    const int hop = 2048;
    juce::dsp::FFT fft (12); // 4096
    std::vector<float> window (win);
    for (int i = 0; i < win; ++i) window[i] = 0.5f * (1.0f - std::cos (2.0f * juce::MathConstants<float>::pi * i / (win-1)));
    std::vector<float> buf (2*win, 0.0f);
    float pcp[12] = {0};

    for (int start = 0; start + win < N; start += hop)
    {
        for (int i = 0; i < win; ++i) buf[i] = mono.getSample (0, start + i) * window[i];
        for (int i = win; i < 2*win; ++i) buf[i] = 0.0f;
        fft.performRealOnlyForwardTransform (buf.data());
        for (int k = 1; k < win/2; ++k)
        {
            float freq = (float) k * (sr / (float) win);
            if (freq < 40.0f || freq > 6000.0f) continue;
            float mag = std::hypot (buf[2*k], buf[2*k+1]);
            int pc = (int) std::round (12.0f * std::log2 (freq / 440.0f) + 69.0f) % 12;
            pc = (pc + 12) % 12;
            pcp[pc] += mag;
        }
    }

    const char* names[12] = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
    int best = 0;
    for (int i = 1; i < 12; ++i) if (pcp[i] > pcp[best]) best = i;
    return names[best];
}

juce::String SmartFeatures::makeTags (const juce::AudioBuffer<float>& audio, float sr)
{
    juce::AudioBuffer<float> mono;
    makeMono (audio, mono);
    const int N = mono.getNumSamples();
    if (N < 1024) return "—";

    // Features
    double hf = 0.0, lf = 0.0;
    int zc = 0;
    for (int i = 1; i < N; ++i)
    {
        if ((mono.getSample (0, i-1) < 0 && mono.getSample (0, i) > 0) ||
            (mono.getSample (0, i-1) > 0 && mono.getSample (0, i) < 0)) zc++;
    }

    // crude spectral split using FFT once
    const int win = 2048;
    juce::dsp::FFT fft (11);
    std::vector<float> buf (2*win, 0.0f);
    for (int i = 0; i < win && i < N; ++i) buf[i] = mono.getSample (0, i);
    fft.performRealOnlyForwardTransform (buf.data());
    for (int k = 1; k < win/2; ++k)
    {
        float mag = std::hypot (buf[2*k], buf[2*k+1]);
        float freq = (float) k * (sr / (float) win);
        if (freq < 2000.0f) lf += mag; else hf += mag;
    }
    double bright = hf / juce::jmax (1.0, lf);
    double zcr = (double) zc / (double) N;

    juce::StringArray tags;
    if (bright > 1.2) tags.add ("Bright"); else tags.add ("Warm");
    if (zcr > 0.08) tags.add ("Percussive"); else tags.add ("Sustained");
    if (bright < 0.8 && zcr < 0.05) tags.add ("Pad");
    return tags.joinIntoString (", ");
}
