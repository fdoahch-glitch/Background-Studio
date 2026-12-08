#pragma once
#include <QAtomicInteger>
#include <QElapsedTimer>
#include <QMutex>
#include <QObject>
#include <QSize>
#include <QTimer>
#include <QVideoFrame>
class QVideoSink;
class FramePipeline final : public QObject {
    Q_OBJECT
    Q_PROPERTY(quint64 frameCount READ frameCount NOTIFY statsChanged)
    Q_PROPERTY(double fpsEstimate READ fpsEstimate NOTIFY statsChanged)
    Q_PROPERTY(QString frameSize READ frameSize NOTIFY statsChanged)
    Q_PROPERTY(bool connected READ connected NOTIFY connectedChanged)
public:
    explicit FramePipeline(QObject *parent = nullptr);
    quint64 frameCount() const;
    double fpsEstimate() const;
    QString frameSize() const;
    bool connected() const;
    Q_INVOKABLE bool attachVideoSink(QObject *sinkObject);
signals:
    void statsChanged();
    void connectedChanged();
    void frameReady(const QVideoFrame &frame);
private:
    void recordFrame(const QVideoFrame &frame);
    void publishStats();
    QVideoSink *m_sink = nullptr;
    QAtomicInteger<quint64> m_totalFrames { 0 };
    QAtomicInteger<quint64> m_intervalFrames { 0 };
    mutable QMutex m_sizeMutex;
    QSize m_lastFrameSize;
    QTimer m_statsTimer;
    QElapsedTimer m_clock;
    qint64 m_lastStatsTimeMs = 0;
    double m_fpsEstimate = 0.0;
    bool m_connected = false;
};
