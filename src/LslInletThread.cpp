#include "LslInletThread.h"
#include "StreamDiscovery.h"
#include <lsl_cpp.h>

LslInletThread::LslInletThread(const QString &name, const QString &type,
                               const QString &sourceId, int channelCount,
                               double nominalSrate, QObject *parent)
    : QThread(parent)
    , m_name(name)
    , m_type(type)
    , m_sourceId(sourceId)
    , m_channelCount(channelCount)
    , m_nominalSrate(nominalSrate)
{
}

LslInletThread::~LslInletThread()
{
    stopInlet();
    wait();
}

void LslInletThread::stopInlet()
{
    m_stopRequested = true;
}

void LslInletThread::run()
{
    try {
        // Resolve the specific stream by source_id
        std::string pred = "source_id='" + m_sourceId.toStdString() + "'";
        auto results = lsl::resolve_stream(pred, 1, 5.0);
        if (results.empty() || m_stopRequested)
            return;

        lsl::stream_inlet inlet(results[0], 360, 0, false);
        inlet.open_stream(5.0);
        emit connected();

        const int nCh = m_channelCount;
        const int maxSamples = 1024;

        while (!m_stopRequested) {
            std::vector<std::vector<float>> chunk;
            std::vector<double> timestamps;

            try {
                inlet.pull_chunk(chunk, timestamps);
            } catch (...) {
                if (!m_stopRequested)
                    emit connectionLost();
                return;
            }

            if (timestamps.empty()) {
                QThread::msleep(5);
                continue;
            }

            int numSamples = static_cast<int>(timestamps.size());
            QVector<QVector<float>> qChunk(numSamples);
            for (int s = 0; s < numSamples; ++s) {
                qChunk[s].resize(nCh);
                if (s < static_cast<int>(chunk.size())) {
                    for (int ch = 0; ch < nCh && ch < static_cast<int>(chunk[s].size()); ++ch)
                        qChunk[s][ch] = chunk[s][ch];
                }
            }

            QVector<double> qTimestamps(numSamples);
            for (int i = 0; i < numSamples; ++i)
                qTimestamps[i] = timestamps[i];

            emit newSamples(qChunk, qTimestamps);
        }
    } catch (const std::exception &) {
        if (!m_stopRequested)
            emit connectionLost();
    }
}
