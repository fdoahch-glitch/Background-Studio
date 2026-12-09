#include "SegmentationService.h"
#include <algorithm>
#include <QMetaObject>

SegmentationService::SegmentationService(QObject *parent)
    : QObject(parent), m_engine(createSegmentationEngine())
{
    // Start only after every member, including atomics and status, is initialized.
    m_worker = std::thread(&SegmentationService::workerLoop, this);
}

SegmentationService::~SegmentationService()
{
    m_stopping.store(true, std::memory_order_release);
    m_wake.notify_one();
    if (m_worker.joinable()) m_worker.join();
}

bool SegmentationService::enabled() const { return m_enabled.load(std::memory_order_acquire); }
QString SegmentationService::status() const { std::lock_guard<std::mutex> lock(m_mutex); return m_status; }
quint64 SegmentationService::processedFrames() const { return m_processed.load(); }
quint64 SegmentationService::droppedFrames() const { return m_dropped.load(); }
QString SegmentationService::backend() const { return m_engine->backendName(); }

void SegmentationService::setEnabled(bool value)
{
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (value && m_modelLoaded.load(std::memory_order_acquire)) {
            m_enabled.store(true, std::memory_order_release);
            m_status = QStringLiteral("Segmentación activa");
        } else {
            m_enabled.store(false, std::memory_order_release);
            m_status = m_modelLoaded.load(std::memory_order_acquire)
                ? QStringLiteral("Modelo listo · detenido")
                : QStringLiteral("Segmentación detenida");
        }
    }
    emit stateChanged();
}

bool SegmentationService::loadModel(const QString &path)
{
    setEnabled(false);
    QString error;
    bool loaded = false;
    {
        std::lock_guard<std::mutex> lock(m_engineMutex);
        loaded = m_engine->loadModel(path, &error);
    }
    m_modelLoaded.store(loaded, std::memory_order_release);
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_status = loaded ? QStringLiteral("Modelo listo · ") + m_engine->backendName()
                          : QStringLiteral("No se pudo cargar: ") + error;
    }
    emit stateChanged();
    return loaded;
}

void SegmentationService::setThreshold(double value)
{
    m_threshold.store(static_cast<float>(std::clamp(value, 0.05, 0.95)));
}

void SegmentationService::submitFrame(const QVideoFrame &frame)
{
    if (!enabled() || !frame.isValid() || m_stopping.load(std::memory_order_acquire))
        return;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_pending.has_value()) m_dropped.fetch_add(1);
        m_pending = frame;
    }
    m_wake.notify_one();
}

void SegmentationService::workerLoop()
{
    while (!m_stopping.load(std::memory_order_acquire)) {
        QVideoFrame frame;
        {
            std::unique_lock<std::mutex> lock(m_mutex);
            m_wake.wait(lock, [this] {
                return m_stopping.load(std::memory_order_acquire) || m_pending.has_value();
            });
            if (m_stopping.load(std::memory_order_acquire)) break;
            frame = *m_pending;
            m_pending.reset();
        }
        if (!enabled()) continue;
        const QImage image = frame.toImage();
        if (image.isNull()) continue;
        QString error;
        QImage mask;
        {
            std::lock_guard<std::mutex> lock(m_engineMutex);
            mask = m_engine->segment(image, m_threshold.load(), &error);
        }
        if (!mask.isNull()) {
            m_processed.fetch_add(1);
            emit maskReady(mask);
            emit statsChanged();
        } else if (!error.isEmpty()) {
            m_enabled.store(false, std::memory_order_release);
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                m_status = QStringLiteral("Error de segmentación: ") + error;
            }
            QMetaObject::invokeMethod(this, [this] { emit stateChanged(); }, Qt::QueuedConnection);
        }
    }
}
