#pragma once
#include <QImage>
#include <QString>
#include <memory>
class SegmentationEngine {
public:
 virtual ~SegmentationEngine() = default;
 virtual bool loadModel(const QString &path, QString *error) = 0;
 virtual QImage segment(const QImage &frame, float threshold, QString *error) = 0;
 virtual QString backendName() const = 0;
};
std::unique_ptr<SegmentationEngine> createSegmentationEngine();
bool isUsableSegmentationModel(const QString &path, QString *reason = nullptr);
QImage makeSegmentationMask(const float *values, int width, int height, float threshold);
