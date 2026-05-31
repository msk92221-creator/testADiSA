#include "FFTProcessor.h"
#include <vector>
#include <complex>
#include <cmath>
#include <algorithm>

using namespace std;

vector<complex<float>> FFTProcessor::fftprocess(vector<complex<float>>& buffer, bool isforward, int Nfft, int numSamples)
{
    vector<complex<float>> fftresult(Nfft, complex<float>(0.0f, 0.0f));

    if (buffer.empty()) {
        return fftresult;
    }

    // buffer가 Nfft보다 작아도 범위를 넘지 않도록 보호
    int N = std::min<int>(Nfft, static_cast<int>(buffer.size()));

    for (int k = 0; k < Nfft; k++) {
        for (int n = 0; n < N; n++) {
            float sign = isforward ? -1.0f : 1.0f;
            float theta = sign * 2.0f * PI * k * n / Nfft;
            complex<float> W = polar(1.0f, theta);
            fftresult[k] += buffer[n] * W;
        }
    }

    return fftresult;
}
