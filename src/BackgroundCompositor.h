#pragma once

#include <QImage>
#include <QString>

class BackgroundCompositor final
{
public:
    enum class Mode { Transparent, Image, Video, Blur };

    struct Settings {
        Mode mode = Mode::Transparent;
        int edgeRadius = 2;
        float feather = 0.12f;
        int blurRadius = 14;
    };

    static QImage refineMask(const QImage &mask, int radius, float feather);
    static QImage blurImage(const QImage &image, int radius);
    static QImage coverImage(const QImage &image, const QSize &targetSize);
    static QImage compose(const QImage &foreground, const QImage &mask,
                          const QImage &background, const Settings &settings,
                          QString *error = nullptr);
};
