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
