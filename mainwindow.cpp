#include "mainwindow.h"
#include <QPainter>
#include <QPen>
#include <QPaintEvent>
#include <algorithm>
#include <cmath>
#include <limits>

// =================== SpectrogramWidget ===================

SpectrogramWidget::SpectrogramWidget(QWidget* parent)
    : QWidget(parent)
{
    setMinimumSize(400, 250);
}

void SpectrogramWidget::setData(const QImage& img, int timeBins, int freqBins, int hop)
{
    m_image    = img;
    m_timeBins = timeBins;
    m_freqBins = freqBins;
    m_hop      = (hop > 0) ? hop : 1;
    update();
}

void SpectrogramWidget::setBoxes(const std::vector<TFBox>& boxes)
{
    m_boxes = boxes;
    update();
}

void SpectrogramWidget::paintEvent(QPaintEvent* /*event*/)
{
    QPainter p(this);
    p.fillRect(rect(), Qt::black);

    if (m_image.isNull() || m_timeBins <= 0 || m_freqBins <= 0)
        return;

    // 스펙트로그램이 그려질 실제 영역 (축 여백 제외)
    int plotX = m_marginLeft;
    int plotY = m_marginTop;
    int plotW = width()  - m_marginLeft - m_marginRight;
    int plotH = height() - m_marginTop  - m_marginBottom;
    if (plotW <= 0 || plotH <= 0) return;

    QRect plotRect(plotX, plotY, plotW, plotH);

    // 1) 스펙트로그램 이미지를 plot 영역에 늘려 그림
    p.drawImage(plotRect, m_image);

    // 2) 박스 그리기 (이미지 픽셀 좌표 -> 화면 좌표 변환)
    QPen boxPen(Qt::white);
    boxPen.setWidth(2);
    p.setPen(boxPen);
    p.setBrush(Qt::NoBrush);

    for (const TFBox& b : m_boxes) {
        int fx0 = std::clamp(b.xStartIdx / m_hop, 0, m_timeBins - 1);
        int fx1 = std::clamp(b.xEndIdx   / m_hop, 0, m_timeBins - 1);
        int by0 = std::clamp(b.yStartIdx, 0, m_freqBins - 1);
        int by1 = std::clamp(b.yEndIdx,   0, m_freqBins - 1);

        // 이미지 x: 프레임 -> 화면 x
        double sx0 = plotX + (double)fx0 / m_timeBins * plotW;
        double sx1 = plotX + (double)(fx1 + 1) / m_timeBins * plotW;
        // 이미지 y는 위(0)가 높은 주파수. 화면도 위가 높은 freq가 되도록:
        // freq bin이 클수록 위로 -> 화면 y 작게
        double sy_top    = plotY + (double)(m_freqBins - 1 - by1) / m_freqBins * plotH;
        double sy_bottom = plotY + (double)(m_freqBins - by0)     / m_freqBins * plotH;

        QRectF r(QPointF(sx0, sy_top), QPointF(sx1, sy_bottom));
        p.drawRect(r);
    }

    // 3) 축 그리기
    p.setPen(QPen(Qt::white, 1));
    p.drawRect(plotRect); // 테두리

    QFont f = p.font();
    f.setPointSize(8);
    p.setFont(f);

    // ----- X축: sample index -----
    int xTicks = 6;
    int maxSample = m_timeBins * m_hop; // 대략적인 최대 sample idx
    for (int i = 0; i <= xTicks; ++i) {
        double frac = (double)i / xTicks;
        int sx = plotX + (int)(frac * plotW);
        int sampleIdx = (int)(frac * maxSample);

        p.drawLine(sx, plotY + plotH, sx, plotY + plotH + 5); // 눈금
        p.drawText(QRect(sx - 40, plotY + plotH + 6, 80, 18),
                   Qt::AlignHCenter | Qt::AlignTop,
                   QString::number(sampleIdx));
    }
    // X축 제목
    p.drawText(QRect(plotX, height() - 16, plotW, 16),
               Qt::AlignHCenter | Qt::AlignTop, "Sample Index");

    // ----- Y축: freq bin index (위로 갈수록 큰 bin) -----
    int yTicks = 6;
    for (int i = 0; i <= yTicks; ++i) {
        double frac = (double)i / yTicks;          // 0=아래, 1=위
        int sy = plotY + plotH - (int)(frac * plotH);
        int binIdx = (int)(frac * (m_freqBins - 1));

        p.drawLine(plotX - 5, sy, plotX, sy);       // 눈금
        p.drawText(QRect(0, sy - 9, plotX - 8, 18),
                   Qt::AlignRight | Qt::AlignVCenter,
                   QString::number(binIdx));
    }
    // Y축 제목 (세로로 회전)
    p.save();
    p.translate(14, plotY + plotH / 2);
    p.rotate(-90);
    p.drawText(QRect(-plotH / 2, -10, plotH, 20),
               Qt::AlignHCenter | Qt::AlignVCenter, "Freq Index (bin)");
    p.restore();
}

// =================== MainWindow ===================

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("STFT Spectrogram");
    resize(960, 560);

    m_view = new SpectrogramWidget(this);
    setCentralWidget(m_view);
}

MainWindow::~MainWindow() {}

QColor MainWindow::jetColor(float v)
{
    v = std::clamp(v, 0.0f, 1.0f);
    float r = std::clamp(1.5f - std::fabs(4.0f * v - 3.0f), 0.0f, 1.0f);
    float g = std::clamp(1.5f - std::fabs(4.0f * v - 2.0f), 0.0f, 1.0f);
    float b = std::clamp(1.5f - std::fabs(4.0f * v - 1.0f), 0.0f, 1.0f);
    return QColor(int(r * 255), int(g * 255), int(b * 255));
}

void MainWindow::setSpectrogramData(const std::vector<std::vector<float>>& stftResult, int hop)
{
    if (stftResult.empty() || stftResult[0].empty()) return;

    int timeBins = static_cast<int>(stftResult.size());
    int freqBins = static_cast<int>(stftResult[0].size());
    m_hop = (hop > 0) ? hop : 1;

    float minVal = std::numeric_limits<float>::max();
    float maxVal = std::numeric_limits<float>::lowest();
    for (int x = 0; x < timeBins; ++x)
        for (int y = 0; y < freqBins; ++y) {
            minVal = std::min(minVal, stftResult[x][y]);
            maxVal = std::max(maxVal, stftResult[x][y]);
        }
    float range = maxVal - minVal;
    if (range < 1e-9f) range = 1e-9f;

    QImage img(timeBins, freqBins, QImage::Format_RGB32);
    for (int x = 0; x < timeBins; ++x)
        for (int y = 0; y < freqBins; ++y) {
            float norm = (stftResult[x][y] - minVal) / range;
            int py = freqBins - 1 - y; // 저주파가 아래로
            img.setPixelColor(x, py, jetColor(norm));
        }

    m_view->setData(img, timeBins, freqBins, m_hop);
    m_view->setBoxes(m_boxes);
}

void MainWindow::addBox(int xStartIdx, int xEndIdx, int yStartIdx, int yEndIdx)
{
    m_boxes.push_back({xStartIdx, xEndIdx, yStartIdx, yEndIdx});
    m_view->setBoxes(m_boxes);
}

void MainWindow::clearBoxes()
{
    m_boxes.clear();
    m_view->setBoxes(m_boxes);
}