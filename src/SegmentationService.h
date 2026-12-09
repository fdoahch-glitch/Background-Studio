#pragma once
#include "SegmentationEngine.h"
#include <QObject>
#include <QVideoFrame>
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <optional>
#include <thread>
class SegmentationService final:public QObject {
 Q_OBJECT
 Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY stateChanged)
 Q_PROPERTY(QString status READ status NOTIFY stateChanged)
 Q_PROPERTY(quint64 processedFrames READ processedFrames NOTIFY statsChanged)
 Q_PROPERTY(quint64 droppedFrames READ droppedFrames NOTIFY statsChanged)
 Q_PROPERTY(QString backend READ backend CONSTANT)
public:
 explicit SegmentationService(QObject*parent=nullptr);~SegmentationService()override;
 bool enabled()const;QString status()const;quint64 processedFrames()const;quint64 droppedFrames()const;QString backend()const;
 void submitFrame(const QVideoFrame&frame);
 Q_INVOKABLE void setEnabled(bool value);Q_INVOKABLE bool loadModel(const QString&path);Q_INVOKABLE void setThreshold(double value);
signals:void stateChanged();void statsChanged();void maskReady(const QImage&mask);
private:void workerLoop();
 std::unique_ptr<SegmentationEngine>m_engine;mutable std::mutex m_mutex,m_engineMutex;
 std::condition_variable m_wake;std::optional<QVideoFrame>m_pending;std::thread m_worker;
 std::atomic_bool m_stopping{false},m_enabled{false},m_modelLoaded{false};std::atomic<quint64>m_processed{0},m_dropped{0};std::atomic<float>m_threshold{0.5f};
 QString m_status{"Carga un modelo ONNX para iniciar la segmentación."};
};
