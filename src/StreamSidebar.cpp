#include "StreamSidebar.h"
#include "StreamDiscovery.h"

#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QHeaderView>
#include <QFont>

StreamSidebar::StreamSidebar(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    auto *header = new QLabel("  LSL Streams");
    header->setStyleSheet(
        "font-size: 13px; font-weight: 600; color: #8890a0; "
        "background: #1a1a24; padding: 10px 8px; border-bottom: 1px solid #2a2a3a;"
    );
    layout->addWidget(header);

    m_tree = new QTreeWidget;
    m_tree->setHeaderHidden(true);
    m_tree->setRootIsDecorated(true);
    m_tree->setAnimated(true);
    m_tree->setIndentation(16);
    m_tree->setStyleSheet(
        "QTreeWidget { background: #16161e; border: none; color: #c0c0d0; font-size: 12px; }"
        "QTreeWidget::item { padding: 4px 2px; }"
        "QTreeWidget::item:selected { background: #2a3a5a; }"
        "QTreeWidget::item:hover { background: #1e2030; }"
        "QTreeWidget::branch { background: #16161e; }"
    );
    layout->addWidget(m_tree, 1);

    setMinimumWidth(220);
    setMaximumWidth(360);
}

void StreamSidebar::updateStreams(const QVector<LslStreamInfo> &streams,
                                  const QVector<QString> &connectedUids)
{
    // Save expansion state
    QSet<QString> expanded;
    for (int i = 0; i < m_tree->topLevelItemCount(); ++i) {
        auto *item = m_tree->topLevelItem(i);
        if (item->isExpanded())
            expanded.insert(item->data(0, Qt::UserRole).toString());
    }

    m_tree->clear();
    m_streams = streams;

    for (int i = 0; i < streams.size(); ++i) {
        const auto &s = streams[i];
        bool isConnected = connectedUids.contains(s.uid);

        // Icon by type
        QString icon = "\xF0\x9F\x93\x8A"; // 📊 default
        QString typeLower = s.type.toLower();
        if (typeLower.contains("eeg") || typeLower.contains("brain"))
            icon = "\xF0\x9F\xA7\xA0"; // 🧠
        else if (typeLower.contains("emg") || typeLower.contains("muscle"))
            icon = "\xF0\x9F\x92\xAA"; // 💪
        else if (typeLower.contains("marker") || typeLower.contains("event"))
            icon = "\xF0\x9F\x93\x8D"; // 📍

        auto *streamItem = new QTreeWidgetItem;
        QString statusDot = isConnected ? "\xE2\x9C\x85" : "\xE2\xAC\x9C"; // ✅ or ⬜
        streamItem->setText(0, QString("%1 %2 %3").arg(statusDot, icon, s.name));
        streamItem->setData(0, Qt::UserRole, s.uid);

        // Metadata
        auto addChild = [&](const QString &label, const QString &value) {
            auto *child = new QTreeWidgetItem(streamItem);
            child->setText(0, QString("  %1: %2").arg(label, value));
            child->setForeground(0, QColor(100, 110, 140));
        };

        addChild("Type", s.type);
        addChild("Channels", QString::number(s.channelCount));
        addChild("Sample Rate", s.nominalSrate > 0
                     ? QString("%1 Hz").arg(s.nominalSrate, 0, 'f', 1)
                     : "irregular");
        addChild("Source", s.sourceId);
        addChild("Host", s.hostname);

        // Connect/Disconnect button item
        auto *btnItem = new QTreeWidgetItem(streamItem);
        btnItem->setText(0, "");
        m_tree->addTopLevelItem(streamItem);

        auto *btn = new QPushButton(isConnected ? "Disconnect" : "Connect");
        btn->setStyleSheet(
            isConnected
            ? "QPushButton { background: #5a2020; color: #ff8080; border: 1px solid #702020; "
              "border-radius: 4px; padding: 3px 12px; font-size: 11px; }"
              "QPushButton:hover { background: #702020; }"
            : "QPushButton { background: #1a3a2a; color: #80ff80; border: 1px solid #205020; "
              "border-radius: 4px; padding: 3px 12px; font-size: 11px; }"
              "QPushButton:hover { background: #205020; }"
        );
        btn->setFixedHeight(26);

        int idx = i;
        QString uid = s.uid;
        if (isConnected) {
            connect(btn, &QPushButton::clicked, this, [this, uid]() {
                emit disconnectRequested(uid);
            });
        } else {
            connect(btn, &QPushButton::clicked, this, [this, uid]() {
                emit connectRequested(uid);
            });
        }
        m_tree->setItemWidget(btnItem, 0, btn);

        // Restore expansion
        if (expanded.contains(s.uid))
            streamItem->setExpanded(true);
        else if (isConnected)
            streamItem->setExpanded(true);
    }
}

void StreamSidebar::clear()
{
    m_tree->clear();
    m_streams.clear();
}
