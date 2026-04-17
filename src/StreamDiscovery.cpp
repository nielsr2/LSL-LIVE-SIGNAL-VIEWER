#include "StreamDiscovery.h"
#include <lsl_cpp.h>

StreamDiscovery::StreamDiscovery(QObject *parent)
    : QThread(parent)
{
}

StreamDiscovery::~StreamDiscovery()
{
    stopDiscovery();
    wait();
}

void StreamDiscovery::stopDiscovery()
{
    m_stopRequested = true;
}

void StreamDiscovery::run()
{
    while (!m_stopRequested) {
        QVector<LslStreamInfo> streams;

        try {
            auto results = lsl::resolve_streams(1.0);

            for (const auto &info : results) {
                LslStreamInfo si;
                si.name = QString::fromStdString(info.name());
                si.type = QString::fromStdString(info.type());
                si.channelCount = info.channel_count();
                si.nominalSrate = info.nominal_srate();
                si.sourceId = QString::fromStdString(info.source_id());
                si.hostname = QString::fromStdString(info.hostname());
                si.uid = QString::fromStdString(info.uid());
                streams.append(si);
            }
        } catch (const std::exception &) {
            // LSL network error — skip this scan cycle
        } catch (...) {
            // Unknown error — skip
        }

        emit streamsUpdated(streams);

        // Wait ~2 seconds between scans, checking stop flag every 200ms
        for (int i = 0; i < 10 && !m_stopRequested; ++i)
            QThread::msleep(200);
    }
}
