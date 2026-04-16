#ifndef LSLINLETTHREAD_H
#define LSLINLETTHREAD_H

#include <QThread>
#include <QVector>
#include <QString>
#include <atomic>
#include <memory>

namespace lsl { class stream_inlet; class stream_info; }

struct LslStreamInfo;

class LslInletThread : public QThread
{
    Q_OBJECT

public:
    explicit LslInletThread(const QString &name, const QString &type,
                            const QString &sourceId, int channelCount,
                            double nominalSrate, QObject *parent = nullptr);
    ~LslInletThread() override;

    void stopInlet();

    QString streamName() const { return m_name; }
    QString streamType() const { return m_type; }
    int channelCount() const { return m_channelCount; }
    double nominalSrate() const { return m_nominalSrate; }

signals:
    void newSamples(QVector<QVector<float>> samples, QVector<double> timestamps);
    void connectionLost();
    void connected();

protected:
    void run() override;

private:
    QString m_name;
    QString m_type;
    QString m_sourceId;
    int m_channelCount;
    double m_nominalSrate;
    std::atomic<bool> m_stopRequested{false};
};

#endif // LSLINLETTHREAD_H
