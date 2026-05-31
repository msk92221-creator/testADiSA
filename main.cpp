#include <QApplication>
#include <algorithm>
#include <iostream>
#include <fstream>
#include <complex>
#include <vector>
#include "FFTProcessor.h"
#include "makespectrogram.h"
#include "mainwindow.h"
#include "automodulationrecognition.h"
#define PI 3.14159265358979323846f
using namespace std;

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    ifstream in("C:\\Work\\FIleTest\\spectrogramTest.bin", ios::binary);
    bool isComplex = true;
    vector<complex<float>> buffer_complex;

    if (!in.is_open()) {
        cout << "file not found!" << endl;
        return -1;
    }

    if (isComplex) {
        in.seekg(0, ios::end);
        size_t fileSize = in.tellg();
        in.seekg(0, ios::beg);
        size_t numSamples = fileSize / sizeof(complex<float>);
        buffer_complex.resize(numSamples);
        in.read(reinterpret_cast<char*>(buffer_complex.data()), fileSize);
        in.close();
    }
    else {
        in.seekg(0, ios::end);
        size_t fileSize = in.tellg();
        in.seekg(0, ios::beg);
        size_t numSamples = fileSize / sizeof(float);
        vector<float> realBuffer(numSamples);
        in.read(reinterpret_cast<char*>(realBuffer.data()), fileSize);
        in.close();
        buffer_complex.assign(realBuffer.begin(), realBuffer.end());
    }

    // ---------- 스펙트로그램 & 검출 파라미터 (반드시 DetectHop과 동일하게) ----------
    int Nfft = 64;
    int overlap = 50;
    int hop = Nfft * (100 - overlap) / 100;
    if (hop < 1) hop = 1;

    // ---------- Spectrogram 생성 (화면 표시용) ----------
    makeSpectrogram ms;
    vector<vector<float>> stftResult = ms.stft(buffer_complex, Nfft, overlap);

    // ---------- CFAR 검출 -> 박스 추출 ----------
    AutoModulationRecognition amr;
    vector<vector<uint8_t>> detectMask = amr.DetectHop(buffer_complex,Nfft, overlap);
    vector<DetectedBox> boxes = amr.ExtractBoxes(detectMask);

    cout << "검출된 박스: " << boxes.size() << endl;

    // ---------- UI 표시 ----------
    MainWindow w;
    w.setSpectrogramData(stftResult, hop);

    // 검출된 박스를 모두 표시 (프레임/bin -> 샘플/bin 변환)
    for (const DetectedBox& b : boxes) {
        int area = (b.tEnd - b.tStart + 1) * (b.fEnd - b.fStart + 1);
        int tWidth  = b.tEnd - b.tStart + 1;   // 시간 방향 폭 (프레임)
        int fHeight = b.fEnd - b.fStart + 1;   // 주파수 방향 높이 (bin)
        if (tWidth < 3) continue;   // 가로로 너무 좁으면 누설/노이즈로 보고 제외
        int xStartIdx = b.tStart * hop;
        int xEndIdx   = b.tEnd * hop;
        int yStartIdx = b.fStart;
        int yEndIdx   = b.fEnd;

        cout << "  box t[" << b.tStart << "~" << b.tEnd << "] f["
             << b.fStart << "~" << b.fEnd << "]" << endl;

        w.addBox(xStartIdx, xEndIdx, yStartIdx, yEndIdx);
    }

    w.show();
    return a.exec();
}