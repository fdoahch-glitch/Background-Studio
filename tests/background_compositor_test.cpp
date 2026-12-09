#include <QtTest>
#include "BackgroundCompositor.h"

class BackgroundCompositorTest final : public QObject
{
    Q_OBJECT
private slots:
    void maskRefinementKeepsDimensions() {
        QImage mask(8, 8, QImage::Format_Grayscale8); mask.fill(255);
        const QImage refined = BackgroundCompositor::refineMask(mask, 2, 0.12f);
        QCOMPARE(refined.size(), mask.size());
        QCOMPARE(refined.format(), QImage::Format_Grayscale8);
    }
    void coverFillsTarget() {
        QImage source(16, 9, QImage::Format_RGB32); source.fill(Qt::red);
        const QImage covered = BackgroundCompositor::coverImage(source, QSize(10, 10));
        QCOMPARE(covered.size(), QSize(10, 10));
    }
    void transparentCompositionPreservesSubjectAlpha() {
        QImage frame(2, 1, QImage::Format_RGB32); frame.fill(Qt::red);
        QImage mask(2, 1, QImage::Format_Grayscale8);
        mask.scanLine(0)[0] = 0; mask.scanLine(0)[1] = 255;
        BackgroundCompositor::Settings settings;
        settings.mode = BackgroundCompositor::Mode::Transparent;
        settings.edgeRadius = 0; settings.feather = 0.0f;
        const QImage output = BackgroundCompositor::compose(frame, mask, {}, settings);
        QVERIFY(!output.isNull());
        QCOMPARE(output.format(), QImage::Format_RGBA8888);
        QCOMPARE(output.constScanLine(0)[3], uchar(0));
        QCOMPARE(output.constScanLine(0)[7], uchar(255));
    }
    void staticImageBackgroundIsComposited() {
        QImage frame(2, 2, QImage::Format_RGB32); frame.fill(Qt::red);
        QImage mask(2, 2, QImage::Format_Grayscale8); mask.fill(0);
        QImage background(2, 2, QImage::Format_RGB32); background.fill(Qt::blue);
        BackgroundCompositor::Settings settings;
        settings.mode = BackgroundCompositor::Mode::Image;
        settings.edgeRadius = 0; settings.feather = 0.0f;
        const QImage output = BackgroundCompositor::compose(frame, mask, background, settings);
        QVERIFY(!output.isNull());
        const QColor pixel = output.pixelColor(0, 0);
        QCOMPARE(pixel.blue(), 255);
        QCOMPARE(pixel.red(), 0);
    }
    void videoFrameCanBeUsedAsBackground() {
        QImage frame(2, 2, QImage::Format_RGB32); frame.fill(Qt::red);
        QImage mask(2, 2, QImage::Format_Grayscale8); mask.fill(0);
        QImage videoFrame(2, 2, QImage::Format_RGB32); videoFrame.fill(Qt::green);
        BackgroundCompositor::Settings settings;
        settings.mode = BackgroundCompositor::Mode::Video;
        settings.edgeRadius = 0; settings.feather = 0.0f;
        const QImage output = BackgroundCompositor::compose(frame, mask, videoFrame, settings);
        QVERIFY(!output.isNull());
        QCOMPARE(output.pixelColor(0, 0).green(), 255);
    }
    void rejectsOversizedFrame() {
        QImage frame(4097, 1, QImage::Format_RGB32); frame.fill(Qt::red);
        QImage mask(4097, 1, QImage::Format_Grayscale8); mask.fill(255);
        BackgroundCompositor::Settings settings;
        QString error;
        QVERIFY(BackgroundCompositor::compose(frame, mask, {}, settings, &error).isNull());
        QVERIFY(!error.isEmpty());
    }
    void blurModeProducesImage() {
        QImage frame(12, 12, QImage::Format_RGB32); frame.fill(Qt::blue);
        QImage mask(12, 12, QImage::Format_Grayscale8); mask.fill(255);
        BackgroundCompositor::Settings settings;
        settings.mode = BackgroundCompositor::Mode::Blur;
        const QImage output = BackgroundCompositor::compose(frame, mask, {}, settings);
        QVERIFY(!output.isNull());
        QCOMPARE(output.size(), frame.size());
    }
};
QTEST_GUILESS_MAIN(BackgroundCompositorTest)
#include "background_compositor_test.moc"
