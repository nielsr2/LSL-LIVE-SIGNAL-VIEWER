#ifndef LIVECHARTVIEW_H
#define LIVECHARTVIEW_H

#include <QWidget>
#include <QChartView>
#include <QChart>
#include <QLineSeries>
#include <QValueAxis>
#include <QVector>
#include <vector>
#include <deque>

class LiveChartView : public QWidget
{
    Q_OBJECT

public:
    explicit LiveChartView(int channelCount, double nominalSrate,
                           const QString &streamName, QWidget *parent = nullptr);
    ~LiveChartView();

    void appendSamples(const QVector<QVector<float>> &samples,
                       const QVector<double> &timestamps);
    void setTimeWindow(double seconds);
    double timeWindow() const { return m_timeWindow; }

    void fitVertical();
    void setChannelVisible(int channelIndex, bool visible);
    int channelCount() const { return m_channelCount; }

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

private:
    void rebuildSeriesData();
    void updateAxes();

    QChartView *m_chartView = nullptr;
    QChart *m_chart = nullptr;
    QValueAxis *m_axisX = nullptr;
    QValueAxis *m_axisY = nullptr;

    int m_channelCount;
    double m_nominalSrate;
    double m_timeWindow = 5.0;

    std::vector<QLineSeries *> m_series;

    // Ring buffer: per-channel deques of (time, value) pairs
    struct Sample {
        double time;
        float value;
    };
    std::vector<std::deque<Sample>> m_buffers;

    // Shared time tracking across all chart instances
    static double s_sharedFirstTime;
    static bool   s_sharedTimeSet;
    static double s_globalLatestTime;

    // For mouse panning
    bool m_isPanning = false;
    QPointF m_lastMousePos;
    bool m_autoScaleY = true;
};

#endif // LIVECHARTVIEW_H
