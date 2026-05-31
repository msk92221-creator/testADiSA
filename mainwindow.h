#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QWidget>
#include <QImage>
#include <vector>

// 스펙트로그램 위에 표시할 박스 (신호 인덱스 기준)
struct TFBox {
    int xStartIdx;  // 시간: 신호 샘플 인덱스
    int xEndIdx;
    int yStartIdx;  // 주파수: FFT bin 인덱스 (0 ~ Nfft-1)
    int yEndIdx;
};

// 스펙트로그램 + 축 눈금을 직접 그리는 커스텀 위젯
class SpectrogramWidget : public QWidget
{
    Q_OBJECT
public:
    explicit SpectrogramWidget(QWidget* parent = nullptr);

    void setData(const QImage& img, int timeBins, int freqBins, int hop);
    void setBoxes(const std::vector<TFBox>& boxes);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QImage m_image;       // 스펙트로그램 원본 이미지
    int m_timeBins = 0;
    int m_freqBins = 0;
    int m_hop = 1;
    std::vector<TFBox> m_boxes;

    // 축 여백(px)
    int m_marginLeft   = 60;
    int m_marginBottom = 40;
    int m_marginTop    = 10;
    int m_marginRight  = 20;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    void setSpectrogramData(const std::vector<std::vector<float>>& stftResult, int hop = 1);
    void addBox(int xStartIdx, int xEndIdx, int yStartIdx, int yEndIdx);
    void clearBoxes();

private:
    QColor jetColor(float v);

    SpectrogramWidget* m_view;
    std::vector<TFBox> m_boxes;
    int m_hop = 1;
};

#endif // MAINWINDOW_H