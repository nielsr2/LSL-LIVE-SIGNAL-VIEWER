#include "MainWindow.h"
#include "StreamDiscovery.h"
#include "LslInletThread.h"
#include "LiveChartView.h"
#include "StreamSidebar.h"

#include <QMenuBar>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QStyle>
#include <QApplication>
#include <QMessageBox>
#include <QFont>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("LSL Live Signal Viewer");
    resize(1280, 780);

    auto *central = new QWidget;
    auto *mainLayout = new QVBoxLayout(central);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // Welcome label
    m_welcomeLabel = new QLabel;
    m_welcomeLabel->setAlignment(Qt::AlignCenter);
    m_welcomeLabel->setText(
        "<div style='text-align:center;'>"
        "<p style='font-size:48px; color:#3a4a6a;'>\xF0\x9F\x93\xA1</p>"
        "<p style='font-size:18px; color:#8890a0; font-weight:600;'>Searching for LSL streams\xE2\x80\xA6</p>"
        "<p style='font-size:13px; color:#5a5a70;'>Connect to a stream from the sidebar</p>"
        "</div>"
    );
    m_welcomeLabel->setStyleSheet(
        "background: #16161e; border: 2px dashed #2a2a3a; border-radius: 12px; margin: 40px;");

    // Sidebar
    m_sidebar = new StreamSidebar;

    // Chart splitter — holds charts side by side (vertical stack)
    m_chartSplitter = new QSplitter(Qt::Vertical);
    m_chartSplitter->setStyleSheet(
        "QSplitter::handle { background: #2a2a3a; height: 3px; }");
    m_chartSplitter->hide();

    // Right panel: welcome OR chart splitter
    m_rightPanel = new QWidget;
    auto *rightLayout = new QVBoxLayout(m_rightPanel);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(0);
    rightLayout->addWidget(m_welcomeLabel, 1);
    rightLayout->addWidget(m_chartSplitter, 1);

    // Outer splitter: sidebar | right panel
    auto *outerSplitter = new QSplitter(Qt::Horizontal);
    outerSplitter->addWidget(m_sidebar);
    outerSplitter->addWidget(m_rightPanel);
    outerSplitter->setStretchFactor(0, 0);
    outerSplitter->setStretchFactor(1, 1);
    outerSplitter->setSizes({260, 1000});
    outerSplitter->setStyleSheet(
        "QSplitter::handle { background: #2a2a3a; width: 2px; }");

    mainLayout->addWidget(outerSplitter, 1);

    // Footer
    auto *footer = new QLabel;
    footer->setText("Made with \xE2\x9D\xA4\xEF\xB8\x8F in Augmented Cognition Lab");
    footer->setAlignment(Qt::AlignCenter);
    footer->setStyleSheet(
        "background: #12121a; color: #5a5a70; padding: 6px; font-size: 11px;");
    footer->setFixedHeight(28);
    mainLayout->addWidget(footer);

    setCentralWidget(central);

    setupMenus();
    setupToolbar();
    setupStatusBar();

    // Sidebar signals
    connect(m_sidebar, &StreamSidebar::connectRequested,
            this, &MainWindow::onConnectRequested);
    connect(m_sidebar, &StreamSidebar::disconnectRequested,
            this, &MainWindow::onDisconnectRequested);

    // Start discovery
    m_discovery = new StreamDiscovery(this);
    connect(m_discovery, &StreamDiscovery::streamsUpdated,
            this, &MainWindow::onStreamsUpdated, Qt::QueuedConnection);
    m_discovery->start();
}

MainWindow::~MainWindow()
{
    m_discovery->stopDiscovery();
    m_discovery->wait();

    for (auto &cs : m_connectedStreams) {
        if (cs.inlet) {
            disconnect(cs.inlet, nullptr, this, nullptr);
            cs.inlet->stopInlet();
            cs.inlet->wait();
            delete cs.inlet;
        }
        delete cs.chart;
    }
    m_connectedStreams.clear();
}

void MainWindow::setupMenus()
{
    auto *fileMenu = menuBar()->addMenu(tr("&File"));
    auto *quitAction = fileMenu->addAction(tr("&Quit"));
    quitAction->setShortcut(QKeySequence::Quit);
    connect(quitAction, &QAction::triggered, this, &QWidget::close);
}

void MainWindow::setupToolbar()
{
    auto *toolbar = addToolBar(tr("Controls"));
    toolbar->setMovable(false);
    toolbar->setIconSize(QSize(20, 20));

    // Time window control
    auto *twLabel = new QLabel(" Time Window: ");
    twLabel->setStyleSheet("color: #8890a0; font-size: 12px;");
    toolbar->addWidget(twLabel);

    m_timeWindowSpin = new QDoubleSpinBox;
    m_timeWindowSpin->setRange(0.5, 120.0);
    m_timeWindowSpin->setValue(5.0);
    m_timeWindowSpin->setSuffix(" s");
    m_timeWindowSpin->setDecimals(1);
    m_timeWindowSpin->setSingleStep(0.5);
    m_timeWindowSpin->setStyleSheet(
        "QDoubleSpinBox { background: #1a1a24; color: #dcdce6; border: 1px solid #3a3a4a; "
        "border-radius: 4px; padding: 3px 8px; font-size: 12px; }"
    );
    m_timeWindowSpin->setFixedWidth(100);
    toolbar->addWidget(m_timeWindowSpin);
    connect(m_timeWindowSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &MainWindow::onTimeWindowChanged);

    toolbar->addSeparator();

    m_fitVAction = toolbar->addAction("\xE2\x86\x95 Fit Y (All)");
    connect(m_fitVAction, &QAction::triggered, this, &MainWindow::onFitVertical);
}

void MainWindow::setupStatusBar()
{
    m_statusLabel = new QLabel(tr("Searching for LSL streams\xE2\x80\xA6"));
    statusBar()->addWidget(m_statusLabel, 1);
}

void MainWindow::onStreamsUpdated(QVector<LslStreamInfo> streams)
{
    m_discoveredStreams = streams;
    updateSidebar();

    int nConnected = m_connectedStreams.size();
    int nDiscovered = streams.size();
    m_statusLabel->setText(QString("Discovered: %1 stream(s) \xC2\xB7 Connected: %2")
                               .arg(nDiscovered).arg(nConnected));
}

void MainWindow::updateSidebar()
{
    QVector<QString> connectedUids;
    for (auto it = m_connectedStreams.constBegin(); it != m_connectedStreams.constEnd(); ++it)
        connectedUids.append(it.key());
    m_sidebar->updateStreams(m_discoveredStreams, connectedUids);
}

void MainWindow::updateChartLayout()
{
    // Show/hide welcome vs chart splitter
    if (m_connectedStreams.isEmpty()) {
        m_chartSplitter->hide();
        m_welcomeLabel->show();
    } else {
        m_welcomeLabel->hide();
        m_chartSplitter->show();
    }
}

void MainWindow::onConnectRequested(const QString &uid)
{
    if (m_connectedStreams.contains(uid))
        return;

    // Find stream info by UID
    const LslStreamInfo *si = nullptr;
    for (const auto &s : m_discoveredStreams) {
        if (s.uid == uid) { si = &s; break; }
    }
    if (!si) return;

    auto *inlet = new LslInletThread(si->name, si->type, si->sourceId,
                                      si->channelCount, si->nominalSrate, this);

    auto *chart = new LiveChartView(si->channelCount, si->nominalSrate, si->name);
    chart->setTimeWindow(m_timeWindowSpin->value());
    m_chartSplitter->addWidget(chart);

    ConnectedStream cs;
    cs.uid = si->uid;
    cs.name = si->name;
    cs.inlet = inlet;
    cs.chart = chart;
    m_connectedStreams[si->uid] = cs;

    connect(inlet, &LslInletThread::newSamples, this, &MainWindow::onNewSamples,
            Qt::QueuedConnection);
    connect(inlet, &LslInletThread::connectionLost, this, &MainWindow::onConnectionLost,
            Qt::QueuedConnection);

    inlet->start();

    updateChartLayout();
    updateSidebar();
}

void MainWindow::onDisconnectRequested(const QString &uid)
{
    auto it = m_connectedStreams.find(uid);
    if (it == m_connectedStreams.end())
        return;

    // Disconnect signals first to prevent queued signals from arriving after deletion
    disconnect(it->inlet, nullptr, this, nullptr);

    it->inlet->stopInlet();
    it->inlet->wait();
    it->inlet->deleteLater();

    it->chart->setParent(nullptr);
    it->chart->deleteLater();

    m_connectedStreams.erase(it);

    updateChartLayout();
    updateSidebar();
}

void MainWindow::onNewSamples(QVector<QVector<float>> samples, QVector<double> timestamps)
{
    auto *inlet = qobject_cast<LslInletThread *>(sender());
    if (!inlet) return;

    for (auto &cs : m_connectedStreams) {
        if (cs.inlet == inlet && cs.chart) {
            cs.chart->appendSamples(samples, timestamps);
            break;
        }
    }
}

void MainWindow::onConnectionLost()
{
    auto *inlet = qobject_cast<LslInletThread *>(sender());
    if (!inlet) return;

    for (auto it = m_connectedStreams.begin(); it != m_connectedStreams.end(); ++it) {
        if (it->inlet == inlet) {
            QString name = it->name;

            disconnect(inlet, nullptr, this, nullptr);
            inlet->wait();
            inlet->deleteLater();

            it->chart->setParent(nullptr);
            it->chart->deleteLater();

            m_connectedStreams.erase(it);

            updateChartLayout();
            updateSidebar();
            m_statusLabel->setText(QString("Connection lost: %1").arg(name));
            break;
        }
    }
}

void MainWindow::onTimeWindowChanged(double value)
{
    for (auto &cs : m_connectedStreams) {
        if (cs.chart)
            cs.chart->setTimeWindow(value);
    }
}

void MainWindow::onFitVertical()
{
    // Fit Y on all connected charts
    for (auto &cs : m_connectedStreams) {
        if (cs.chart)
            cs.chart->fitVertical();
    }
}
