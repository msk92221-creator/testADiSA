#ifndef MAKESPECTROGRAM_H
#define MAKESPECTROGRAM_H

#include "FFTProcessor.h"

class makeSpectrogram
{
private:
    FFTProcessor m_fftprocessor;

public:
    makeSpectrogram();
    vector<vector<float>> stft(vector<complex<float>>& buffer, int Nfft, int overlap);
};

#endif // MAKESPECTROGRAM_H
