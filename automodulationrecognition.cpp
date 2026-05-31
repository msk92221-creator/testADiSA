#include <cstdint>
#include <cmath>
#include <complex>
#include <vector>
#include <algorithm>
#include <queue>

#include "automodulationrecognition.h"
#include "FFTProcessor.h"
#include "makespectrogram.h"

using namespace std;

AutoModulationRecognition::AutoModulationRecognition() {}

// 전체 신호 중 특정 구간에 해당하는 신호 sigIn을 받아서 AMR 수행
void AutoModulationRecognition::RunAutoModulationRecognition(vector<complex<float>>& sigIn, int Nfft, int overlap)
{
    int hop = Nfft * (100 - overlap) / 100;   // DetectHop과 같은 값

    // 1) 홉신호 감지
    vector<vector<uint8_t>> detectMask = DetectHop(sigIn, Nfft, overlap);

    // 2) 검출 마스크 -> 박스 후보 추출
    vector<DetectedBox> boxes = ExtractBoxes(detectMask);

    // 3) 박스마다 잘라서 변조방식 측정
    for (const DetectedBox& b : boxes) {
        // 작은 덩어리(노이즈)는 건너뛰기
        int area = (b.tEnd - b.tStart + 1) * (b.fEnd - b.fStart + 1);
        if (area < 3) continue;

        // 프레임 -> 샘플 인덱스 변환 (croptfBox는 샘플 단위)
        int xStartIdx = b.tStart * hop;
        int xEndIdx   = std::min((int)sigIn.size() - 1, b.tEnd * hop + Nfft);
        int yStartIdx = b.fStart;   // bin은 그대로
        int yEndIdx   = b.fEnd;

        vector<complex<float>> cropped =
            croptfBox(sigIn, xStartIdx, xEndIdx, yStartIdx, yEndIdx);

        // TODO: cropped를 변조 분류로 넘기기
    }
}

vector<complex<float>> AutoModulationRecognition::croptfBox(vector<complex<float>>& sigAll, int xStartIdx, int xEndIdx, int yStartIdx, int yEndIdx)
{
    // 시간축 범위 제한하기
    vector<complex<float>> cropSigTmp(
        sigAll.begin() + xStartIdx,
        sigAll.begin() + xEndIdx + 1
        );
    // for (int i = xStartIdx; i <= xEndIdx; i++){
    //     cropSigTmp[i] = sigAll[xStartIdx+i];
    // }


    // 주파수축 범위 제한하기 : 먼저 fft한다음 원하는 나머지구간 제로패딩 후 ifft (Nfft 크기 유지)
    FFTProcessor fp;
    bool isforward = true;
    int numSamples = cropSigTmp.size();
    int Nfft = cropSigTmp.size();
    cropSigTmp = fp.fftprocess(cropSigTmp, isforward, Nfft, numSamples);

    int validYStart = std::max(0, yStartIdx);
    int validYEnd = std::min(Nfft - 1, yEndIdx);

    for (int i = 0; i < validYStart; ++i)
    {
        cropSigTmp[i] = complex<float>(0.0f,0.0f);
    }
    for (int i = validYEnd + 1; i < Nfft; ++i)
    {
        cropSigTmp[i] = complex<float>(0.0f,0.0f);
    }

    bool isInverse = false;
    vector<complex<float>> finalCroppedTimeSignal = fp.fftprocess(cropSigTmp, isInverse, Nfft, numSamples);

    // 신호 Out
    return finalCroppedTimeSignal;
}

vector<vector<uint8_t>> AutoModulationRecognition::DetectHop(vector<complex<float>> &sigIn,int Nfft, int overlap)
{
    makeSpectrogram ms;
    vector<vector<float>> stftMag = ms.stft(sigIn, Nfft, overlap);  // 이미 |x|^2 (파워)

    int T = static_cast<int>(stftMag.size());
    int F = static_cast<int>(stftMag[0].size());

    int Gt = 4, Gf = 4;
    int Tt = 4, Tf = 4;
    float PFa = 1e-3f;

    vector<vector<uint8_t>> detectMask(T, vector<uint8_t>(F, 0));

    for (int t = 0; t < T; ++t) {
        for (int f = 0; f < F; ++f) {

            float trainSum = 0.0f;
            int   trainCnt = 0;

            for (int dt = -(Gt + Tt); dt <= (Gt + Tt); ++dt) {
                for (int df = -(Gf + Tf); df <= (Gf + Tf); ++df) {

                    int tt = t + dt;
                    int ff = f + df;
                    if (tt < 0 || tt >= T || ff < 0 || ff >= F) continue;

                    bool inGuard = (dt >= -Gt && dt <= Gt && df >= -Gf && df <= Gf);
                    if (inGuard) continue;

                    trainSum += stftMag[tt][ff];
                    trainCnt++;
                }
            }

            if (trainCnt == 0) continue;

            float noiseEst  = trainSum / trainCnt;
            float alpha     = trainCnt * (pow(PFa, -1.0f / trainCnt) - 1.0f);
            float threshold = alpha * noiseEst;

            float cut = stftMag[t][f];
            if (cut > threshold) {
                detectMask[t][f] = 1;
            }
        }
    }

    return detectMask;
}

#include <queue>

vector<DetectedBox> AutoModulationRecognition::ExtractBoxes(const vector<vector<uint8_t>>& mask)
{
    vector<DetectedBox> boxes;
    int T = static_cast<int>(mask.size());
    if (T == 0) return boxes;
    int F = static_cast<int>(mask[0].size());

    // 방문 기록 (이미 어떤 덩어리에 속한 셀인지)
    vector<vector<uint8_t>> visited(T, vector<uint8_t>(F, 0));

    // 8방향 이웃 (대각선 포함)
    const int dt8[8] = {-1,-1,-1, 0, 0, 1, 1, 1};
    const int df8[8] = {-1, 0, 1,-1, 1,-1, 0, 1};

    for (int t = 0; t < T; ++t) {
        for (int f = 0; f < F; ++f) {
            if (mask[t][f] == 0 || visited[t][f]) continue;

            // 새 덩어리 시작 -> BFS로 연결된 1들을 전부 수집
            int tMin = t, tMax = t, fMin = f, fMax = f;
            std::queue<std::pair<int,int>> q;
            q.push({t, f});
            visited[t][f] = 1;

            while (!q.empty()) {
                auto [ct, cf] = q.front(); q.pop();
                tMin = std::min(tMin, ct); tMax = std::max(tMax, ct);
                fMin = std::min(fMin, cf); fMax = std::max(fMax, cf);

                for (int k = 0; k < 8; ++k) {
                    int nt = ct + dt8[k];
                    int nf = cf + df8[k];
                    if (nt < 0 || nt >= T || nf < 0 || nf >= F) continue;
                    if (mask[nt][nf] && !visited[nt][nf]) {
                        visited[nt][nf] = 1;
                        q.push({nt, nf});
                    }
                }
            }

            boxes.push_back({tMin, tMax, fMin, fMax});
        }
    }
    return boxes;
}