#pragma once
#include "BackgroundCompositor.h"
#include <QObject>
#include <QVideoFrame>
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <optional>
#include <thread>

class BackgroundCompositorService final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool hasComposite READ hasComposite NOTIFY compositeChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(QString mode READ mode NOTIFY statusChanged)
public:
    explicit BackgroundCompositorService(QObject *parent = nullptr);
    ~BackgroundCompositorService() override;
    bool hasComposite() const;
    QString status() const;
    QString mode() const;
    void submitFrame(const QVideoFrame &frame);
    void submitMask(const QImage &mask);
    Q_INVOKABLE bool setBackgroundImage(const QString &path);
    Q_INVOKABLE void setMode(const QString &mode);
    Q_INVOKABLE void setEdgeRadius(int radius);
    Q_INVOKABLE void setFeather(double value);
    Q_INVOKABLE void setBlurRadius(int radius);
    Q_INVOKABLE void clearComposite();
    Q_INVOKABLE void attachBackgroundVideoSink(QObject *sinkObject);
signals:
    void compositeReady(const QImage &image);
    void compositeChanged();
    void statusChanged();
private:
    void submitBackgroundVideoFrame(const QVideoFrame &frame);
    void workerLoop();
    mutable std::mutex m_mutex;
    std::condition_variable m_wake;
    std::optional<QVideoFrame> m_frame;
    std::optional<QImage> m_mask;
    std::optional<QVideoFrame> m_videoFrame;
    QImage m_backgroundImage;
    QString m_pendingImagePath;
    BackgroundCompositor::Settings m_settings;
    std::thread m_worker;
    std::atomic_bool m_stopping{false};
    std::atomic_bool m_hasComposite{false};
    QString m_status{QStringLiteral("Esperando máscara de segmentación.")};
    QString m_modeName{QStringLiteral("Transparente")};
    QObject *m_videoSinkObject = nullptr;
};
