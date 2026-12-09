#include "BackgroundCompositor.h"

#include <algorithm>
#include <cmath>
#include <QPainter>

namespace {
int clampRadius(int radius) { return std::clamp(radius, 0, 32); }

QImage normalizedMask(const QImage &input, const QSize &size)
{
    if (input.isNull() || !size.isValid()) return {};
    return input.convertToFormat(QImage::Format_Grayscale8).scaled(
        size, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
}

QImage boxBlurGray(const QImage &source, int radius)
{
    if (source.isNull() || radius <= 0) return source;
    const int w = source.width(), h = source.height();
    QImage horizontal(w, h, QImage::Format_Grayscale8);
    QImage output(w, h, QImage::Format_Grayscale8);
    if (horizontal.isNull() || output.isNull()) return {};
    for (int y = 0; y < h; ++y) {
        const uchar *in = source.constScanLine(y);
        uchar *out = horizontal.scanLine(y);
        int sum = 0;
        for (int x = -radius; x <= radius; ++x)
            sum += in[std::clamp(x, 0, w - 1)];
        for (int x = 0; x < w; ++x) {
            out[x] = uchar(sum / (2 * radius + 1));
            sum -= in[std::clamp(x - radius, 0, w - 1)];
            sum += in[std::clamp(x + radius + 1, 0, w - 1)];
        }
    }
    for (int x = 0; x < w; ++x) {
        int sum = 0;
        for (int y = -radius; y <= radius; ++y)
            sum += horizontal.constScanLine(std::clamp(y, 0, h - 1))[x];
        for (int y = 0; y < h; ++y) {
            output.scanLine(y)[x] = uchar(sum / (2 * radius + 1));
            sum -= horizontal.constScanLine(std::clamp(y - radius, 0, h - 1))[x];
            sum += horizontal.constScanLine(std::clamp(y + radius + 1, 0, h - 1))[x];
        }
    }
    return output;
}
}

QImage BackgroundCompositor::refineMask(const QImage &input, int radius, float feather)
{
    if (input.isNull()) return {};
    QImage gray = input.convertToFormat(QImage::Format_Grayscale8);
    QImage softened = boxBlurGray(gray, clampRadius(radius));
    if (softened.isNull()) return {};
    const float softness = std::clamp(feather, 0.0f, 0.5f);
    const int low = int(255.0f * (0.5f - softness));
    const int high = int(255.0f * (0.5f + softness));
    for (int y = 0; y < softened.height(); ++y) {
        uchar *line = softened.scanLine(y);
        for (int x = 0; x < softened.width(); ++x) {
            const int v = line[x];
            if (softness <= 0.001f) line[x] = v >= 128 ? 255 : 0;
            else if (v <= low) line[x] = 0;
            else if (v >= high) line[x] = 255;
            else line[x] = uchar((v - low) * 255 / std::max(1, high - low));
        }
    }
    return softened;
}

QImage BackgroundCompositor::blurImage(const QImage &image, int radius)
{
    if (image.isNull()) return {};
    const int r = clampRadius(radius);
    if (r == 0) return image.convertToFormat(QImage::Format_RGBA8888);
    // Downsample before the separable blur to keep the cost bounded for webcam frames.
    const QSize reduced(std::max(1, image.width() / 3), std::max(1, image.height() / 3));
    QImage small = image.scaled(reduced, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                       .convertToFormat(QImage::Format_Grayscale8);
    // Blur each RGB channel independently.
    QImage rgb = image.convertToFormat(QImage::Format_RGB888);
    QImage out(rgb.size(), QImage::Format_RGB888);
    if (out.isNull()) return {};
    const int step = std::max(1, r / 3);
    for (int channel = 0; channel < 3; ++channel) {
        QImage plane(rgb.size(), QImage::Format_Grayscale8);
        for (int y = 0; y < rgb.height(); ++y) {
            const uchar *src = rgb.constScanLine(y);
            uchar *dst = plane.scanLine(y);
            for (int x = 0; x < rgb.width(); ++x) dst[x] = src[x * 3 + channel];
        }
        QImage blurred = boxBlurGray(plane, step);
        for (int y = 0; y < out.height(); ++y) {
            const uchar *src = blurred.constScanLine(y);
            uchar *dst = out.scanLine(y);
            for (int x = 0; x < out.width(); ++x) dst[x * 3 + channel] = src[x];
        }
    }
    Q_UNUSED(small);
    return out.convertToFormat(QImage::Format_RGBA8888);
}

QImage BackgroundCompositor::coverImage(const QImage &image, const QSize &targetSize)
{
    if (image.isNull() || !targetSize.isValid()) return {};
    const QImage scaled = image.scaled(targetSize, Qt::KeepAspectRatioByExpanding,
                                       Qt::SmoothTransformation);
    const int x = std::max(0, (scaled.width() - targetSize.width()) / 2);
    const int y = std::max(0, (scaled.height() - targetSize.height()) / 2);
    return scaled.copy(x, y, targetSize.width(), targetSize.height());
}

QImage BackgroundCompositor::compose(const QImage &foreground, const QImage &mask,
                                     const QImage &background, const Settings &settings,
                                     QString *error)
{
    if (foreground.isNull() || mask.isNull()) {
        if (error) *error = QStringLiteral("Se requiere un fotograma y una máscara válidos.");
        return {};
    }
    const QSize size = foreground.size();
    QImage alpha = normalizedMask(mask, size);
    if (alpha.isNull()) {
        if (error) *error = QStringLiteral("No se pudo normalizar la máscara.");
        return {};
    }
    alpha = refineMask(alpha, settings.edgeRadius, settings.feather);
    QImage front = foreground.convertToFormat(QImage::Format_RGBA8888);
    for (int y = 0; y < front.height(); ++y) {
        uchar *pixels = front.scanLine(y);
        const uchar *maskLine = alpha.constScanLine(y);
        for (int x = 0; x < front.width(); ++x) pixels[x * 4 + 3] = maskLine[x];
    }
    if (settings.mode == Mode::Transparent) {
        if (error) error->clear();
        return front;
    }

    QImage back;
    if (settings.mode == Mode::Blur) {
        QImage source = foreground;
        for (int y = 0; y < source.height(); ++y) {
            uchar *pixels = source.scanLine(y);
            Q_UNUSED(pixels);
        }
        back = blurImage(foreground, settings.blurRadius);
    } else {
        if (background.isNull()) {
            if (error) *error = QStringLiteral("Selecciona una imagen o vídeo de fondo.");
            return {};
        }
        back = coverImage(background, size);
    }
    if (back.isNull()) {
        if (error) *error = QStringLiteral("No se pudo preparar el fondo.");
        return {};
    }
    QImage result = back.convertToFormat(QImage::Format_RGBA8888);
    QPainter painter(&result);
    painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
    painter.drawImage(0, 0, front);
    painter.end();
    if (error) error->clear();
    return result;
}
