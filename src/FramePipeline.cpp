#include "FramePipeline.h"
#include <QElapsedTimer>
#include <QMutexLocker>
#include <QVideoSink>

FramePipeline::FramePipeline(QObject *parent) : QObject(parent)
{
    m_statsTimer.setInterval(500);
    connect(&m_statsTimer, &QTimer::timeout, this, &FramePipeline::publishStats);
    m_statsTimer.start();
    static QElapsedTimer clock;
    if (!clock.isValid()) clock.start();
    m_lastStatsTimeMs = clock.elapsed();
}
quint64 FramePipeline::frameCount() const { return m_totalFrames.loadAcquire(); }
double FramePipeline::fpsEstimate() const { return m_fpsEstimate; }
QString FramePipeline::frameSize() const
{
    QMutexLocker locker(&m_sizeMutex);
    if (!m_lastFrameSize.isValid()) return QStringLiteral("--");
    return QStringLiteral("%1 × %2").arg(m_lastFrameSize.width()).arg(m_lastFrameSize.height());
}
bool FramePipeline::connected() const { return m_connected; }

bool FramePipeline::attachVideoSink(QObject *sinkObject)
{
    auto *sink = qobject_cast<QVideoSink *>(sinkObject);
    if (!sink) return false;
    if (m_sink == sink) return true;
    if (m_sink) disconnect(m_sink, nullptr, this, nullptr);
    m_sink = sink;
    connect(m_sink, &QVideoSink::videoFrameChanged, this,
            [this](const QVideoFrame &frame) { recordFrame(frame); },
            Qt::DirectConnection);
    m_connected = true;
    emit connectedChanged();
    return true;
}
void FramePipeline::recordFrame(const QVideoFrame &frame)
{
    if (!frame.isValid()) return;
    m_totalFrames.fetchAndAddRelaxed(1);
    m_intervalFrames.fetchAndAddRelaxed(1);
    {
        QMutexLocker locker(&m_sizeMutex);
        m_lastFrameSize = frame.size();
    }
    // Keep this callback short. AI consumers must hand frames to a bounded worker queue.
    emit frameReady(frame);
}
void FramePipeline::publishStats()
{
    static QElapsedTimer clock;
    if (!clock.isValid()) clock.start();
    const qint64 now = clock.elapsed();
    const qint64 elapsed = qMax<qint64>(1, now - m_lastStatsTimeMs);
    const quint64 frames = m_intervalFrames.fetchAndStoreRelaxed(0);
    m_fpsEstimate = static_cast<double>(frames) * 1000.0 / static_cast<double>(elapsed);
    m_lastStatsTimeMs = now;
    emit statsChanged();
}
