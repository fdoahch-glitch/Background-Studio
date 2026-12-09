#include "BackgroundCompositorService.h"
#include <QFileInfo>
#include <QMetaObject>
#include <QVideoSink>
#include <algorithm>

BackgroundCompositorService::BackgroundCompositorService(QObject *parent) : QObject(parent)
{
    m_worker = std::thread(&BackgroundCompositorService::workerLoop, this);
}
BackgroundCompositorService::~BackgroundCompositorService()
{
    m_stopping.store(true, std::memory_order_release);
    m_wake.notify_one();
    if (m_worker.joinable()) m_worker.join();
}
bool BackgroundCompositorService::hasComposite() const { return m_hasComposite.load(std::memory_order_acquire); }
QString BackgroundCompositorService::status() const { std::lock_guard<std::mutex> lock(m_mutex); return m_status; }
QString BackgroundCompositorService::mode() const { std::lock_guard<std::mutex> lock(m_mutex); return m_modeName; }

void BackgroundCompositorService::submitFrame(const QVideoFrame &frame)
{
    if (!frame.isValid() || m_stopping.load(std::memory_order_acquire)) return;
    { std::lock_guard<std::mutex> lock(m_mutex); m_frame = frame; }
    m_wake.notify_one();
}
void BackgroundCompositorService::submitMask(const QImage &mask)
{
    if (mask.isNull() || m_stopping.load(std::memory_order_acquire)) return;
    { std::lock_guard<std::mutex> lock(m_mutex); m_mask = mask; }
    m_wake.notify_one();
}
bool BackgroundCompositorService::setBackgroundImage(const QString &path)
{
    const QFileInfo info(path);
    if (!info.exists() || !info.isFile() || !info.isReadable()) {
        { std::lock_guard<std::mutex> lock(m_mutex); m_status = QStringLiteral("La ruta de la imagen no existe o no es legible."); }
        emit statusChanged();
        return false;
    }
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pendingImagePath = path;
        m_status = QStringLiteral("Cargando imagen de fondo...");
    }
    emit statusChanged();
    m_wake.notify_one();
    return true;
}

void BackgroundCompositorService::setMode(const QString &value)
{
    BackgroundCompositor::Mode next = BackgroundCompositor::Mode::Transparent;
    QString label = QStringLiteral("Transparente");
    if (value == QStringLiteral("image")) { next = BackgroundCompositor::Mode::Image; label = QStringLiteral("Imagen"); }
    else if (value == QStringLiteral("video")) { next = BackgroundCompositor::Mode::Video; label = QStringLiteral("Vídeo"); }
    else if (value == QStringLiteral("blur")) { next = BackgroundCompositor::Mode::Blur; label = QStringLiteral("Desenfoque"); }
    { std::lock_guard<std::mutex> lock(m_mutex); m_settings.mode = next; m_modeName = label; m_status = QStringLiteral("Modo: ") + label; }
    emit statusChanged(); m_wake.notify_one();
}
void BackgroundCompositorService::setEdgeRadius(int radius)
{
    { std::lock_guard<std::mutex> lock(m_mutex); m_settings.edgeRadius = std::clamp(radius, 0, 16); }
    m_wake.notify_one();
}
void BackgroundCompositorService::setFeather(double value)
{
    { std::lock_guard<std::mutex> lock(m_mutex); m_settings.feather = float(std::clamp(value, 0.0, 0.5)); }
    m_wake.notify_one();
}
void BackgroundCompositorService::setBlurRadius(int radius)
{
    { std::lock_guard<std::mutex> lock(m_mutex); m_settings.blurRadius = std::clamp(radius, 0, 32); }
    m_wake.notify_one();
}
void BackgroundCompositorService::clearComposite()
{
    m_hasComposite.store(false, std::memory_order_release);
    emit compositeChanged();
}
void BackgroundCompositorService::attachBackgroundVideoSink(QObject *sinkObject)
{
    auto *sink = qobject_cast<QVideoSink *>(sinkObject);
    if (!sink || sink == m_videoSinkObject) return;
    if (m_videoSinkObject) disconnect(m_videoSinkObject, nullptr, this, nullptr);
    m_videoSinkObject = sink;
    connect(sink, &QVideoSink::videoFrameChanged, this,
            [this](const QVideoFrame &frame) { submitBackgroundVideoFrame(frame); },
            Qt::DirectConnection);
}
void BackgroundCompositorService::submitBackgroundVideoFrame(const QVideoFrame &frame)
{
    if (!frame.isValid()) return;
    { std::lock_guard<std::mutex> lock(m_mutex); m_videoFrame = frame; }
    m_wake.notify_one();
}
void BackgroundCompositorService::workerLoop()
{
    while (!m_stopping.load(std::memory_order_acquire)) {
        QVideoFrame frame, videoFrame;
        QImage mask, background;
        BackgroundCompositor::Settings settings;
        {
            std::unique_lock<std::mutex> lock(m_mutex);
            m_wake.wait(lock, [this] {
                return m_stopping.load(std::memory_order_acquire) ||
                       !m_pendingImagePath.isEmpty() || (m_frame.has_value() && m_mask.has_value());
            });
            if (m_stopping.load(std::memory_order_acquire)) break;
            if (!m_pendingImagePath.isEmpty()) {
                const QString path = m_pendingImagePath;
                m_pendingImagePath.clear();
                lock.unlock();
                QImage loaded(path);
                {
                    std::lock_guard<std::mutex> imageLock(m_mutex);
                    if (loaded.isNull()) m_status = QStringLiteral("No se pudo decodificar la imagen de fondo.");
                    else { m_backgroundImage = loaded; m_status = QStringLiteral("Imagen de fondo cargada."); }
                }
                QMetaObject::invokeMethod(this, [this] { emit statusChanged(); }, Qt::QueuedConnection);
                continue;
            }
            frame = *m_frame; m_frame.reset();
            mask = *m_mask; m_mask.reset();
            settings = m_settings;
            background = m_backgroundImage;
            if (m_videoFrame.has_value()) videoFrame = *m_videoFrame;
        }
        const QImage foreground = frame.toImage();
        if (foreground.isNull()) continue;
        if (settings.mode == BackgroundCompositor::Mode::Video && videoFrame.isValid())
            background = videoFrame.toImage();
        QString error;
        const QImage result = BackgroundCompositor::compose(foreground, mask, background, settings, &error);
        if (result.isNull()) {
            { std::lock_guard<std::mutex> lock(m_mutex); m_status = error; }
            QMetaObject::invokeMethod(this, [this] { emit statusChanged(); }, Qt::QueuedConnection);
            continue;
        }
        m_hasComposite.store(true, std::memory_order_release);
        QMetaObject::invokeMethod(this, [this, result] {
            emit compositeReady(result);
            emit compositeChanged();
        }, Qt::QueuedConnection);
    }
}
