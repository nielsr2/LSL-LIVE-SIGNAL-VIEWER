#include "LiveChartView.h"

#include <QVBoxLayout>
#include <QMouseEvent>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>
#include <limits>

static const QColor kChannelColors[] = {
    QColor(80, 160, 255), QColor(255, 120, 80), QColor(100, 220, 140),
    QColor(220, 180, 60), QColor(180, 100, 255), QColor(255, 100, 180),
    QColor(80, 220, 220), QColor(200, 200, 100), QColor(160, 120, 220),
    QColor(120, 200, 80), QColor(255, 160, 120), QColor(100, 180, 220)
};
static constexpr int kNumColors = 12;

// Maximum points per series before decimation kicks in
static constexpr int kMaxPointsPerSeries = 4000;

// Static shared time origin for all charts
double LiveChartView::s_sharedFirstTime  = -1.0;
bool   LiveChartView::s_sharedTimeSet    = false;
double LiveChartView::s_globalLatestTime = 0.0;

LiveChartView::LiveChartView(int channelCount, double nominalSrate,
                             const QString &streamName, QWidget *parent)
    : QWidget(parent)
    , m_channelCount(channelCount)
    , m_nominalSrate(nominalSrate > 0 ? nominalSrate : 100.0)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_chart = new QChart;
    m_chart->setAnimationOptions(QChart::NoAnimation);
    m_chart->legend()->hide();
    m_chart->setBackgroundBrush(QBrush(QColor(22, 22, 30)));
    m_chart->setPlotAreaBackgroundBrush(QBrush(QColor(26, 26, 36)));
    m_chart->setPlotAreaBackgroundVisible(true);
    m_chart->setTitleBrush(QBrush(QColor(200, 200, 220)));
    m_chart->setMargins(QMargins(4, 4, 4, 4));
    m_chart->setTitle(streamName);

    m_axisX = new QValueAxis;
    m_axisX->setTitleText("Time (s)");
    m_axisX->setLabelsColor(QColor(140, 150, 180));
    m_axisX->setTitleBrush(QBrush(QColor(140, 150, 180)));
    m_axisX->setGridLineColor(QColor(40, 40, 55));
    m_chart->addAxis(m_axisX, Qt::AlignBottom);

    m_axisY = new QValueAxis;
    m_axisY->setTitleText("Amplitude");
    m_axisY->setLabelsColor(QColor(140, 150, 180));
    m_axisY->setTitleBrush(QBrush(QColor(140, 150, 180)));
    m_axisY->setGridLineColor(QColor(40, 40, 55));
    m_chart->addAxis(m_axisY, Qt::AlignLeft);

    m_buffers.resize(channelCount);

    for (int ch = 0; ch < channelCount; ++ch) {
        auto *series = new QLineSeries;
        series->setName(QString("Ch %1").arg(ch));
        QColor c = kChannelColors[ch % kNumColors];
        series->setColor(c);
        QPen pen = series->pen();
        pen.setWidthF(1.2);
        series->setPen(pen);

        m_chart->addSeries(series);
        series->attachAxis(m_axisX);
        series->attachAxis(m_axisY);
        m_series.push_back(series);
    }

    if (channelCount > 1) {
        m_chart->legend()->show();
        m_chart->legend()->setLabelColor(QColor(180, 180, 200));
        m_chart->legend()->setBrush(QBrush(QColor(22, 22, 30, 180)));
    }

    m_chartView = new QChartView(m_chart);
    m_chartView->setRenderHint(QPainter::Antialiasing);
    m_chartView->viewport()->installEventFilter(this);
    layout->addWidget(m_chartView, 1);

    m_axisX->setRange(0, m_timeWindow);
    m_axisY->setRange(-1, 1);
}

LiveChartView::~LiveChartView() = default;

void LiveChartView::setTimeWindow(double seconds)
{
    m_timeWindow = std::max(0.5, std::min(seconds, 120.0));
    updateAxes();
}

void LiveChartView::appendSamples(const QVector<QVector<float>> &samples,
                                  const QVector<double> &timestamps)
{
    if (samples.isEmpty() || timestamps.isEmpty())
        return;

    // Convert timestamps to relative time using shared origin
    if (!s_sharedTimeSet) {
        s_sharedFirstTime = timestamps[0];
        s_sharedTimeSet = true;
    }

    for (int s = 0; s < samples.size(); ++s) {
        double t = timestamps[s] - s_sharedFirstTime;
        if (t > s_globalLatestTime)
            s_globalLatestTime = t;

        for (int ch = 0; ch < m_channelCount && ch < samples[s].size(); ++ch) {
            m_buffers[ch].push_back({t, samples[s][ch]});
        }
    }

    // Trim old data (keep 2x time window for smooth scrolling)
    double cutoff = s_globalLatestTime - m_timeWindow * 2.0;
    for (int ch = 0; ch < m_channelCount; ++ch) {
        while (!m_buffers[ch].empty() && m_buffers[ch].front().time < cutoff)
            m_buffers[ch].pop_front();
    }

    rebuildSeriesData();
    updateAxes();
}

void LiveChartView::rebuildSeriesData()
{
    double windowStart = s_globalLatestTime - m_timeWindow;
    double windowEnd = s_globalLatestTime;

    for (int ch = 0; ch < m_channelCount; ++ch) {
        const auto &buf = m_buffers[ch];
        if (buf.empty()) {
            m_series[ch]->clear();
            continue;
        }

        // Find start index in deque
        int startIdx = 0;
        for (int i = 0; i < static_cast<int>(buf.size()); ++i) {
            if (buf[i].time >= windowStart) {
                startIdx = i;
                break;
            }
            startIdx = i;
        }

        int visibleCount = static_cast<int>(buf.size()) - startIdx;
        if (visibleCount <= 0) {
            m_series[ch]->clear();
            continue;
        }

        QVector<QPointF> points;

        if (visibleCount <= kMaxPointsPerSeries) {
            points.reserve(visibleCount);
            for (int i = startIdx; i < static_cast<int>(buf.size()); ++i) {
                points.append(QPointF(buf[i].time, buf[i].value));
            }
        } else {
            // Min-max decimation
            int binSize = visibleCount / (kMaxPointsPerSeries / 2);
            if (binSize < 1) binSize = 1;
            points.reserve(kMaxPointsPerSeries + 2);

            for (int i = startIdx; i < static_cast<int>(buf.size()); i += binSize) {
                int end = std::min(i + binSize, static_cast<int>(buf.size()));
                float minVal = std::numeric_limits<float>::max();
                float maxVal = std::numeric_limits<float>::lowest();
                double minT = 0, maxT = 0;
                for (int j = i; j < end; ++j) {
                    if (buf[j].value < minVal) { minVal = buf[j].value; minT = buf[j].time; }
                    if (buf[j].value > maxVal) { maxVal = buf[j].value; maxT = buf[j].time; }
                }
                if (minT <= maxT) {
                    points.append(QPointF(minT, minVal));
                    points.append(QPointF(maxT, maxVal));
                } else {
                    points.append(QPointF(maxT, maxVal));
                    points.append(QPointF(minT, minVal));
                }
            }
        }

        m_series[ch]->replace(points);
    }
}

void LiveChartView::updateAxes()
{
    double windowStart = s_globalLatestTime - m_timeWindow;
    double windowEnd = s_globalLatestTime;
    m_axisX->setRange(windowStart, windowEnd);

    if (m_autoScaleY) {
        double minY = std::numeric_limits<double>::max();
        double maxY = std::numeric_limits<double>::lowest();

        for (int ch = 0; ch < m_channelCount; ++ch) {
            if (!m_series[ch]->isVisible()) continue;
            for (const auto &s : m_buffers[ch]) {
                if (s.time < windowStart) continue;
                if (s.value < minY) minY = s.value;
                if (s.value > maxY) maxY = s.value;
            }
        }

        if (minY < maxY) {
            double margin = (maxY - minY) * 0.05;
            if (margin < 1e-9) margin = 1.0;
            m_axisY->setRange(minY - margin, maxY + margin);
        }
    }
}

void LiveChartView::fitVertical()
{
    m_autoScaleY = true;
    updateAxes();
}

void LiveChartView::setChannelVisible(int channelIndex, bool visible)
{
    if (channelIndex >= 0 && channelIndex < static_cast<int>(m_series.size()))
        m_series[channelIndex]->setVisible(visible);
}

bool LiveChartView::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == m_chartView->viewport()) {
        if (event->type() == QEvent::Wheel) {
            auto *we = static_cast<QWheelEvent *>(event);
            // Vertical scroll zooms Y axis
            double factor = we->angleDelta().y() > 0 ? 0.8 : 1.25;
            double yMin = m_axisY->min();
            double yMax = m_axisY->max();
            double yCenter = (yMin + yMax) / 2.0;
            double yRange = (yMax - yMin) * factor;
            m_axisY->setRange(yCenter - yRange / 2, yCenter + yRange / 2);
            m_autoScaleY = false;
            return true;
        }

        if (event->type() == QEvent::MouseButtonPress) {
            auto *me = static_cast<QMouseEvent *>(event);
            if (me->button() == Qt::MiddleButton) {
                m_isPanning = true;
                m_lastMousePos = me->position();
                return true;
            }
        }
        if (event->type() == QEvent::MouseMove && m_isPanning) {
            auto *me = static_cast<QMouseEvent *>(event);
            QPointF delta = me->position() - m_lastMousePos;
            m_chart->scroll(0, delta.y()); // only vertical pan
            m_lastMousePos = me->position();
            m_autoScaleY = false;
            return true;
        }
        if (event->type() == QEvent::MouseButtonRelease) {
            auto *me = static_cast<QMouseEvent *>(event);
            if (me->button() == Qt::MiddleButton) {
                m_isPanning = false;
                return true;
            }
        }
    }
    return QWidget::eventFilter(obj, event);
}
