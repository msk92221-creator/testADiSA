#pragma once
#include <vector>
#include <complex>
#include <iostream>

#define PI 3.14159265358979323846f

using namespace std;

class FFTProcessor
{
private:
    int m_Nfft;
    bool m_isforward;
    int m_numSamples;
    bool m_isComplex;

public:
    vector<complex<float>> fftprocess(vector<complex<float>>& buffer, bool isforward, int Nfft, int numSamples);
};
