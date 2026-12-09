#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QCoreApplication>
#include <QQmlContext>
#include <QUrl>
#include "FramePipeline.h"
#include "SegmentationService.h"
int main(int argc,char*argv[]){
 QGuiApplication app(argc,argv);
 QCoreApplication::setApplicationName("AI Background Studio");
 QCoreApplication::setOrganizationName("Open Creative Tools");
 QCoreApplication::setApplicationVersion("0.2.0");
 QQmlApplicationEngine engine;FramePipeline framePipeline;SegmentationService segmentationService;
 engine.rootContext()->setContextProperty("framePipeline",&framePipeline);
 engine.rootContext()->setContextProperty("segmentationService",&segmentationService);
 QObject::connect(&framePipeline,&FramePipeline::frameReady,&segmentationService,
  [&segmentationService](const QVideoFrame&frame){segmentationService.submitFrame(frame);},Qt::DirectConnection);
 const QUrl mainUrl(QStringLiteral("qrc:/qt/qml/AIBackgroundStudio/app/qml/Main.qml"));
 QObject::connect(&engine,&QQmlApplicationEngine::objectCreationFailed,&app,[]{QCoreApplication::exit(EXIT_FAILURE);},Qt::QueuedConnection);
 engine.load(mainUrl);return app.exec();
}
