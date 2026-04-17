#include <QApplication>
#include <QSplashScreen>
#include <QPixmap>
#include <QPainter>
#include <QPainterPath>
#include <QTimer>
#include <QFont>
#include <QMetaType>
#include <QVector>
#include <QIcon>
#include "MainWindow.h"
#include "StreamDiscovery.h"

#ifdef QT_STATICPLUGIN
#include <QtPlugin>
Q_IMPORT_PLUGIN(QWindowsIntegrationPlugin)
#endif

static QPixmap createSplashPixmap()
{
    QPixmap pix(600, 360);
    pix.fill(QColor(24, 24, 32));

    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing);

    // Gradient accent bar
    QLinearGradient grad(0, 0, 600, 0);
    grad.setColorAt(0.0, QColor(60, 200, 140));
    grad.setColorAt(1.0, QColor(80, 140, 255));
    p.fillRect(0, 0, 600, 6, grad);

    // App title
    QFont titleFont("Segoe UI", 28, QFont::Bold);
    p.setFont(titleFont);
    p.setPen(QColor(240, 240, 255));
    p.drawText(pix.rect().adjusted(0, 60, 0, 0), Qt::AlignHCenter | Qt::AlignTop,
               "LSL Live Signal Viewer");

    // Subtitle
    QFont subFont("Segoe UI", 14);
    p.setFont(subFont);
    p.setPen(QColor(140, 150, 180));
    p.drawText(pix.rect().adjusted(0, 120, 0, 0), Qt::AlignHCenter | Qt::AlignTop,
               "Discover  \xC2\xB7  Connect  \xC2\xB7  Visualize");

    // Animated-looking signal wave decoration
    p.setPen(QPen(QColor(60, 200, 140, 100), 2));
    for (int wave = 0; wave < 4; ++wave) {
        QPainterPath path;
        double yBase = 190 + wave * 22;
        double freq = 0.03 + wave * 0.015;
        double amp = 10.0 + wave * 3.0;
        path.moveTo(40, yBase);
        for (int x = 40; x <= 560; x += 2) {
            double y = yBase + amp * std::sin((x + wave * 50) * freq);
            path.lineTo(x, y);
        }
        p.drawPath(path);
    }

    // Footer
    QFont footFont("Segoe UI", 10);
    p.setFont(footFont);
    p.setPen(QColor(120, 130, 160));
    p.drawText(pix.rect().adjusted(0, 0, 0, -20), Qt::AlignHCenter | Qt::AlignBottom,
               "Made with \xE2\x9D\xA4 in Augmented Cognition Lab");

    // Version
    QFont verFont("Segoe UI", 9);
    p.setFont(verFont);
    p.setPen(QColor(80, 90, 110));
    p.drawText(pix.rect().adjusted(0, 0, -15, -20), Qt::AlignRight | Qt::AlignBottom,
               "v1.0.0");

    p.end();
    return pix;
}

static QPixmap createIconPixmap()
{
    const int sz = 256;
    QPixmap pix(sz, sz);
    pix.fill(QColor(24, 24, 32));

    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing);

    // Gradient accent bar at top
    QLinearGradient grad(0, 0, sz, 0);
    grad.setColorAt(0.0, QColor(60, 200, 140));
    grad.setColorAt(1.0, QColor(80, 140, 255));
    p.fillRect(0, 0, sz, 8, grad);

    // Signal waves
    for (int wave = 0; wave < 4; ++wave) {
        double t = wave / 3.0;
        QColor c(int(60 + 20 * t), int(200 - 60 * t), int(140 + 115 * t), 200);
        p.setPen(QPen(c, 3));
        QPainterPath path;
        double yBase = sz * 0.2 + wave * (sz * 0.65 / 3.0);
        double freq = (0.03 + wave * 0.015) * 2.0;
        double amp = sz * (0.04 + wave * 0.012);
        double margin = sz * 0.1;
        path.moveTo(margin, yBase);
        for (int x = int(margin); x <= int(sz - margin); x += 2) {
            double y = yBase + amp * std::sin((x + wave * sz * 0.08) * freq);
            path.lineTo(x, y);
        }
        p.drawPath(path);
    }

    p.end();
    return pix;
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("LSL Live Signal Viewer");
    app.setApplicationVersion("1.0.0");

    // Register custom types for cross-thread signal/slot connections
    qRegisterMetaType<QVector<LslStreamInfo>>("QVector<LslStreamInfo>");
    qRegisterMetaType<QVector<QVector<float>>>("QVector<QVector<float>>");
    qRegisterMetaType<QVector<double>>("QVector<double>");

    // Dark fusion style
    app.setStyle("Fusion");
    QPalette darkPalette;
    darkPalette.setColor(QPalette::Window, QColor(30, 30, 38));
    darkPalette.setColor(QPalette::WindowText, QColor(220, 220, 230));
    darkPalette.setColor(QPalette::Base, QColor(22, 22, 30));
    darkPalette.setColor(QPalette::AlternateBase, QColor(36, 36, 46));
    darkPalette.setColor(QPalette::ToolTipBase, QColor(50, 50, 60));
    darkPalette.setColor(QPalette::ToolTipText, QColor(220, 220, 230));
    darkPalette.setColor(QPalette::Text, QColor(220, 220, 230));
    darkPalette.setColor(QPalette::Button, QColor(40, 40, 52));
    darkPalette.setColor(QPalette::ButtonText, QColor(220, 220, 230));
    darkPalette.setColor(QPalette::BrightText, QColor(255, 80, 80));
    darkPalette.setColor(QPalette::Link, QColor(100, 160, 255));
    darkPalette.setColor(QPalette::Highlight, QColor(80, 140, 255));
    darkPalette.setColor(QPalette::HighlightedText, Qt::white);
    darkPalette.setColor(QPalette::PlaceholderText, QColor(100, 100, 120));
    app.setPalette(darkPalette);

    app.setStyleSheet(
        "QToolBar { border: none; background: #1e1e26; spacing: 6px; padding: 4px; }"
        "QToolBar QToolButton { color: #dcdce6; padding: 6px 12px; border-radius: 4px; }"
        "QToolBar QToolButton:hover { background: #2a2a3a; }"
        "QToolBar QToolButton:checked { background: #3a4a6a; }"
        "QStatusBar { background: #16161e; color: #8890a0; }"
        "QTabWidget::pane { border: 1px solid #2a2a3a; }"
        "QTabBar::tab { background: #1e1e26; color: #8890a0; padding: 8px 16px; "
        "  border-top-left-radius: 4px; border-top-right-radius: 4px; margin-right: 2px; }"
        "QTabBar::tab:selected { background: #2a2a3a; color: #dcdce6; }"
        "QTabBar::tab:hover { background: #252534; }"
        "QMenuBar { background: #1e1e26; color: #dcdce6; }"
        "QMenuBar::item:selected { background: #2a2a3a; }"
        "QMenu { background: #1e1e26; color: #dcdce6; border: 1px solid #2a2a3a; }"
        "QMenu::item:selected { background: #3a4a6a; }"
        "QPushButton { background: #2a2a3a; color: #dcdce6; border: 1px solid #3a3a4a; "
        "  border-radius: 4px; padding: 5px 14px; }"
        "QPushButton:hover { background: #3a3a4a; }"
    );

    // Splash screen
    QPixmap splashPix = createSplashPixmap();
    QSplashScreen splash(splashPix);
    splash.show();
    app.processEvents();

    // Set app icon (reuse splash-style icon generated at build time)
    app.setWindowIcon(QIcon(createIconPixmap()));

    MainWindow window;

    QTimer::singleShot(3000, [&]() {
        splash.close();
        window.show();
    });

    return app.exec();
}
