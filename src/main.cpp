#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QCoreApplication>
#include <QQmlContext>
#include <QUrl>
#include <qqml.h>
#include "FramePipeline.h"
#include "SegmentationService.h"
#include "BackgroundCompositorService.h"
#include "CompositedPreview.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QCoreApplication::setApplicationName("AI Background Studio");
    QCoreApplication::setOrganizationName("Open Creative Tools");
    QCoreApplication::setApplicationVersion("0.3.0");

    qmlRegisterType<CompositedPreview>("AIBackgroundStudio", 1, 0, "CompositedPreview");

    QQmlApplicationEngine engine;
    FramePipeline framePipeline;
    SegmentationService segmentationService;
    BackgroundCompositorService compositorService;

    engine.rootContext()->setContextProperty("framePipeline", &framePipeline);
    engine.rootContext()->setContextProperty("segmentationService", &segmentationService);
    engine.rootContext()->setContextProperty("compositorService", &compositorService);

    QObject::connect(&framePipeline, &FramePipeline::frameReady, &segmentationService,
        [&segmentationService](const QVideoFrame &frame) { segmentationService.submitFrame(frame); },
        Qt::DirectConnection);
    QObject::connect(&framePipeline, &FramePipeline::frameReady, &compositorService,
        [&compositorService](const QVideoFrame &frame) { compositorService.submitFrame(frame); },
        Qt::DirectConnection);
    QObject::connect(&segmentationService, &SegmentationService::maskReady, &compositorService,
        [&compositorService](const QImage &mask) { compositorService.submitMask(mask); });

    const QUrl mainUrl(QStringLiteral("qrc:/qt/qml/AIBackgroundStudio/app/qml/Main.qml"));
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [] { QCoreApplication::exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.load(mainUrl);
    return app.exec();
}
