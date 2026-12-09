#include <QtTest>
#include "SegmentationEngine.h"
#include <QTemporaryFile>
class SegmentationEngineTest final:public QObject{
 Q_OBJECT
private slots:
 void rejectsMissingModel(){QString reason;QVERIFY(!isUsableSegmentationModel("missing-model.onnx",&reason));QVERIFY(!reason.isEmpty());}
 void rejectsWrongExtension(){QTemporaryFile f;QVERIFY(f.open());f.write(QByteArray(2048,'x'));f.flush();QVERIFY(!isUsableSegmentationModel(f.fileName(),nullptr));}
 void buildsThresholdMask(){const float v[]={0.1f,0.9f,0.4f,0.8f};QImage m=makeSegmentationMask(v,2,2,0.5f);QVERIFY(!m.isNull());QCOMPARE(m.constScanLine(0)[0],uchar(0));QCOMPARE(m.constScanLine(0)[1],uchar(255));QCOMPARE(m.constScanLine(1)[0],uchar(0));QCOMPARE(m.constScanLine(1)[1],uchar(255));}
 void rejectsInvalidDimensions(){QVERIFY(makeSegmentationMask(nullptr,2,2,0.5f).isNull());QVERIFY(makeSegmentationMask(nullptr,0,2,0.5f).isNull());}
};
QTEST_GUILESS_MAIN(SegmentationEngineTest)
#include "segmentation_engine_test.moc"
