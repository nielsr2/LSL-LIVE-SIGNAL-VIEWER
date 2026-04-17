#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QToolBar>
#include <QAction>
#include <QDoubleSpinBox>
#include <QSplitter>
#include <QTimer>
#include <QMap>
#include <QString>
#include <QVector>
#include <memory>

#include "StreamDiscovery.h"

class LslInletThread;
class LiveChartView;
class StreamSidebar;

struct ConnectedStream {
    QString uid;
    QString name;
    LslInletThread *inlet = nullptr;
    LiveChartView *chart = nullptr;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onStreamsUpdated(QVector<LslStreamInfo> streams);
    void onConnectRequested(const QString &uid);
    void onDisconnectRequested(const QString &uid);
    void onNewSamples(QVector<QVector<float>> samples, QVector<double> timestamps);
    void onConnectionLost();
    void onTimeWindowChanged(double value);
    void onFitVertical();

private:
    void setupMenus();
    void setupToolbar();
    void setupStatusBar();
    void updateSidebar();
    void updateChartLayout();

    StreamDiscovery *m_discovery = nullptr;
    StreamSidebar *m_sidebar = nullptr;
    QSplitter *m_chartSplitter = nullptr;
    QLabel *m_welcomeLabel = nullptr;
    QWidget *m_rightPanel = nullptr;

    QDoubleSpinBox *m_timeWindowSpin = nullptr;
    QAction *m_fitVAction = nullptr;

    QLabel *m_statusLabel = nullptr;

    QVector<LslStreamInfo> m_discoveredStreams;
    QMap<QString, ConnectedStream> m_connectedStreams; // uid -> ConnectedStream
};

#endif // MAINWINDOW_H
