#ifndef STREAMSIDEBAR_H
#define STREAMSIDEBAR_H

#include <QWidget>
#include <QTreeWidget>
#include <QVector>

struct LslStreamInfo;

class StreamSidebar : public QWidget
{
    Q_OBJECT

public:
    explicit StreamSidebar(QWidget *parent = nullptr);

    void updateStreams(const QVector<LslStreamInfo> &streams,
                      const QVector<QString> &connectedUids);
    void clear();

signals:
    void connectRequested(const QString &uid);
    void disconnectRequested(const QString &uid);

private:
    QTreeWidget *m_tree = nullptr;
    QVector<LslStreamInfo> m_streams;
};

#endif // STREAMSIDEBAR_H
