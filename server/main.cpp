#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <ServerManager.h>

using namespace Qt::StringLiterals;

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);

    ServerManager serverManager(12345);

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("serverManager", &serverManager);

    const QUrl url(u"qrc:/ServerAdmin/qml/AdminWindow.qml"_s);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed,
                     &app, []() { QCoreApplication::exit(-1); },
                     Qt::QueuedConnection);
    engine.load(url);

    return app.exec();
}