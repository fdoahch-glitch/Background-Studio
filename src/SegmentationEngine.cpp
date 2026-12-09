#include "SegmentationEngine.h"

#include <QFileInfo>
#include <algorithm>
#include <cmath>
#include <string>

#ifdef AI_BACKGROUND_STUDIO_WITH_CORE_ONNX
#include "core/OnnxSegmentationEngine.h"
#endif

bool isUsableSegmentationModel(const QString &path, QString *reason)
{
    const QFileInfo file(path);
    if (!file.exists() || !file.isFile()) {
        if (reason) *reason = "No se encontró el archivo del modelo ONNX.";
        return false;
    }
    if (!file.isReadable() || file.size() < 1024) {
        if (reason) *reason = "El modelo está vacío o no se puede leer.";
        return false;
    }
    if (file.suffix().compare("onnx", Qt::CaseInsensitive) != 0) {
        if (reason) *reason = "El modelo debe tener extensión .onnx.";
        return false;
    }
    if (reason) reason->clear();
    return true;
}

QImage makeSegmentationMask(const float *values, int width, int height, float threshold)
{
    if (!values || width <= 0 || height <= 0 || width > 8192 || height > 8192)
        return {};

    QImage mask(width, height, QImage::Format_Grayscale8);
    if (mask.isNull())
        return {};

    const float cutoff = std::clamp(threshold, 0.0F, 1.0F);
    for (int y = 0; y < height; ++y) {
        uchar *line = mask.scanLine(y);
        for (int x = 0; x < width; ++x) {
            float probability = values[static_cast<std::size_t>(y) *
                                       static_cast<std::size_t>(width) +
                                       static_cast<std::size_t>(x)];
            if (!std::isfinite(probability))
                probability = 0.0F;
            if (probability < 0.0F || probability > 1.0F)
                probability = 1.0F / (1.0F + std::exp(-std::clamp(probability, -16.0F, 16.0F)));
            line[x] = probability >= cutoff ? 255 : 0;
        }
    }
    return mask;
}

#ifdef AI_BACKGROUND_STUDIO_WITH_CORE_ONNX
namespace {
class QtOnnxAdapter final : public SegmentationEngine {
    std::unique_ptr<aibg::core::ISegmentationEngine> engine_ =
        aibg::core::createOnnxSegmentationEngine();

public:
    bool loadModel(const QString &path, QString *error) override
    {
        QString reason;
        if (!isUsableSegmentationModel(path, &reason)) {
            if (error) *error = reason;
            return false;
        }
        const QByteArray utf8Path = path.toUtf8();
        std::string message;
        const bool loaded = engine_->loadModel(
            std::string_view(utf8Path.constData(), static_cast<std::size_t>(utf8Path.size())),
            message);
        if (error) *error = QString::fromUtf8(message.c_str());
        return loaded;
    }

    QImage segment(const QImage &source, float threshold, QString *error) override
    {
        if (source.isNull()) {
            if (error) *error = "El fotograma está vacío.";
            return {};
        }
        const QImage rgb = source.convertToFormat(QImage::Format_RGB888);
        QImage mask(source.size(), QImage::Format_Grayscale8);
        if (rgb.isNull() || mask.isNull()) {
            if (error) *error = "No se pudo reservar memoria para la máscara.";
            return {};
        }

        const aibg::core::ConstImageView frame{
            rgb.constBits(), static_cast<std::uint32_t>(rgb.width()),
            static_cast<std::uint32_t>(rgb.height()),
            static_cast<std::size_t>(rgb.bytesPerLine()),
            aibg::core::PixelFormat::RGB8
        };
        const aibg::core::MutableImageView output{
            mask.bits(), static_cast<std::uint32_t>(mask.width()),
            static_cast<std::uint32_t>(mask.height()),
            static_cast<std::size_t>(mask.bytesPerLine()),
            aibg::core::PixelFormat::Gray8
        };
        std::string message;
        const bool ok = engine_->segment(frame, {threshold}, output, message);
        if (error) *error = QString::fromUtf8(message.c_str());
        return ok ? mask : QImage{};
    }

    QString backendName() const override
    {
        return QString::fromUtf8(engine_->backendName().data(),
                                 static_cast<qsizetype>(engine_->backendName().size()));
    }
};
}

std::unique_ptr<SegmentationEngine> createSegmentationEngine()
{
    return std::make_unique<QtOnnxAdapter>();
}
#else
namespace {
class UnavailableEngine final : public SegmentationEngine {
public:
    bool loadModel(const QString &, QString *error) override
    {
        if (error) *error = "Esta compilación no incluye ONNX Runtime. Activa AI_BACKGROUND_STUDIO_WITH_ONNXRUNTIME.";
        return false;
    }
    QImage segment(const QImage &, float, QString *error) override
    {
        if (error) *error = "ONNX Runtime no disponible.";
        return {};
    }
    QString backendName() const override { return "No instalado"; }
};
}

std::unique_ptr<SegmentationEngine> createSegmentationEngine()
{
    return std::make_unique<UnavailableEngine>();
}
#endif
