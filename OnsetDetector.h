
#pragma once
#include <JuceHeader.h>

class OnsetDetector
{
public:
    std::vector<int> detect (const juce::AudioBuffer<float>& audio, int sampleRate)
    {
        std::vector<int> onsets;
        const int N = audio.getNumSamples();
        if (N < 2048) return onsets;
        juce::AudioBuffer<float> mono (1, N);
        mono.clear();
        for (int i = 0; i < N; ++i)
        {
            float s = 0.0f;
            for (int ch = 0; ch < audio.getNumChannels(); ++ch)
                s += audio.getSample (ch, i);
            mono.setSample (0, i, s / (float) juce::jmax (1, audio.getNumChannels()));
        }

        // spectral flux-like detector
        const int hop = 256;
        const int win = 1024;
        juce::dsp::FFT fft (10); // 1024
        juce::AudioBuffer<float> window (1, win);
        for (int i = 0; i < win; ++i)
            window.setSample (0, i, 0.5f * (1.0f - std::cos (2.0f * juce::MathConstants<float>::pi * i / (win-1))));

        std::vector<float> prevMag (win/2, 0.0f);
        std::vector<float> flux;
        std::vector<float> fftBuf (2*win, 0.0f);

        for (int start = 0; start + win < N; start += hop)
        {
            for (int i = 0; i < win; ++i)
                fftBuf[i] = mono.getSample (0, start+i) * window.getSample (0, i);
            for (int i = win; i < 2*win; ++i) fftBuf[i] = 0.0f;

            fft.performRealOnlyForwardTransform (fftBuf.data());
            float sum = 0.0f;
            for (int k = 0; k < win/2; ++k)
            {
                float mag = std::hypot (fftBuf[2*k], fftBuf[2*k+1]);
                float d = juce::jmax (0.0f, mag - prevMag[k]);
                sum += d;
                prevMag[k] = mag;
            }
            flux.push_back (sum);
        }

        // pick peaks
        const int M = (int) flux.size();
        for (int i = 2; i < M-2; ++i)
        {
            if (flux[i] > flux[i-1] && flux[i] > flux[i+1] && flux[i] > 1.5f * (flux[i-2] + flux[i+2]) * 0.25f)
            {
                int sampleIndex = (i * hop);
                onsets.push_back (juce::jlimit (0, N-1, sampleIndex));
            }
        }
        return onsets;
    }
};
