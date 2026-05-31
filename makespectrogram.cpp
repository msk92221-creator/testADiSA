#include "makespectrogram.h"
#include <cmath>
#include <algorithm>

makeSpectrogram::makeSpectrogram() {}

// buffer를 Nfft만큼씩 잘라서 STFT 수행. overlap은 % 단위
vector<vector<float>> makeSpectrogram::stft(vector<complex<float>>& buffer, int Nfft, int overlap)
{
    bool isforward = true;
    int numSamples = static_cast<int>(buffer.size());

    // 다음 프레임까지 이동하는 샘플 수(hop)
    int hop = Nfft * (100 - overlap) / 100;
    if (hop < 1) hop = 1; // overlap 100%일 때 무한루프 방지

    vector<vector<float>> spectrogram;

    // 완전한 프레임만 처리: startIdx + Nfft <= numSamples
    for (int startIdx = 0; startIdx + Nfft <= numSamples; startIdx += hop) {

        vector<complex<float>> frame(Nfft);
        for (int i = 0; i < Nfft; i++) {
            frame[i] = buffer[startIdx + i];
        }

        vector<complex<float>> fftResult = m_fftprocessor.fftprocess(frame, isforward, Nfft, Nfft);

        vector<float> magSpectrum(Nfft);
        for (int k = 0; k < Nfft; ++k) {
            float mag = abs(fftResult[k]);

            magSpectrum[k] = mag * mag;
            // dB 스케일을 원하면:
            // magSpectrum[k] = 20.0f * std::log10(std::abs(fftResult[k]) + 1e-6f);
        }
        spectrogram.push_back(magSpectrum);
    }

    return spectrogram;
}
