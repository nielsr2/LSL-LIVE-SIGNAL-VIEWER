#ifndef STREAMDISCOVERY_H
#define STREAMDISCOVERY_H

#include <QThread>
#include <QVector>
#include <QString>
#include <atomic>

struct LslStreamInfo {
    QString name;
    QString type;
    int channelCount = 0;
    double nominalSrate = 0.0;
    QString sourceId;
    QString hostname;
    QString uid;

    bool operator==(const LslStreamInfo &o) const {
        return uid == o.uid;
    }
};

Q_DECLARE_METATYPE(LslStreamInfo)

class StreamDiscovery : public QThread
{
    Q_OBJECT

public:
    explicit StreamDiscovery(QObject *parent = nullptr);
    ~StreamDiscovery() override;

    void stopDiscovery();

signals:
    void streamsUpdated(QVector<LslStreamInfo> streams);

protected:
    void run() override;

private:
    std::atomic<bool> m_stopRequested{false};
};

#endif // STREAMDISCOVERY_H
