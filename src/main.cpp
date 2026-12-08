#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QCoreApplication>
#include <QQmlContext>
#include <QUrl>
#include "FramePipeline.h"
int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QCoreApplication::setApplicationName("AI Background Studio");
    QCoreApplication::setOrganizationName("Open Creative Tools");
    QCoreApplication::setApplicationVersion("0.1.0");
    QQmlApplicationEngine engine;
    FramePipeline framePipeline;
    engine.rootContext()->setContextProperty(QStringLiteral("framePipeline"), &framePipeline);
    const QUrl mainUrl(QStringLiteral("qrc:/qt/qml/AIBackgroundStudio/app/qml/Main.qml"));
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     []() { QCoreApplication::exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.load(mainUrl);
    return app.exec();
}
