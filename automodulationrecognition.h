#ifndef AUTOMODULATIONRECOGNITION_H
#define AUTOMODULATIONRECOGNITION_H
#include <complex>
#include <vector>
#include <cstdint>
using namespace std;
// 검출된 신호 하나의 시간/주파수 범위 (프레임·bin 단위)
struct DetectedBox {
    int tStart, tEnd;   // 시간 프레임
    int fStart, fEnd;   // 주파수 bin
};

// detectMask에서 신호 덩어리들을 박스로 묶어 반환

class AutoModulationRecognition
{
public:
    AutoModulationRecognition();
    void RunAutoModulationRecognition(vector<complex<float>>& sigIn, int Nfft, int overlap);
    vector<complex<float>> croptfBox(vector<complex<float>>& sigAll, int xStartIdx, int xEndIdx, int yStartIdx, int yEndIdx);
    vector<vector<uint8_t>> DetectHop(vector<complex<float>> &sigIn, int Nfft, int overlap);
    vector<DetectedBox> ExtractBoxes(const vector<vector<uint8_t>>& mask);

};

#endif // AUTOMODULATIONRECOGNITION_H
