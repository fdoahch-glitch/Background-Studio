#include <QtTest>
#include "FramePipeline.h"
#include <QVideoSink>
class FramePipelineTest final : public QObject {
    Q_OBJECT
private slots:
    void startsInKnownState() {
        FramePipeline pipeline;
        QCOMPARE(pipeline.frameCount(), quint64(0));
        QCOMPARE(pipeline.fpsEstimate(), 0.0);
        QCOMPARE(pipeline.frameSize(), QStringLiteral("--"));
        QVERIFY(!pipeline.connected());
    }
    void rejectsNonVideoSink() {
        FramePipeline pipeline;
        QObject notASink;
        QVERIFY(!pipeline.attachVideoSink(&notASink));
        QVERIFY(!pipeline.connected());
    }
    void acceptsVideoSink() {
        QVideoSink sink;
        FramePipeline pipeline;
        QVERIFY(pipeline.attachVideoSink(&sink));
        QVERIFY(pipeline.connected());
        QVERIFY(pipeline.attachVideoSink(&sink));
    }
};
QTEST_GUILESS_MAIN(FramePipelineTest)
#include "frame_pipeline_test.moc"
