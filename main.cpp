#include <QGuiApplication>
#include<QApplication>
#include<QQmlContext>
#include <QQmlApplicationEngine>
#include"ImageHelper.h"
#include"backend.h"
#include"imageprovider.h"
#include"datasql.h"
#include"CameraHelper.h"
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QQmlApplicationEngine engine;
    QString pluginPath = "D:/QT5.15/6.11.0/msvc2022_64/plugins/sqldrivers/qsqlmysql.dll";
    QPluginLoader loader(pluginPath);
    DataSql dataSql;

    ImageHelper imageHelper;
    CameraHelper * cameraHelper=new CameraHelper;
    ImageProvider * imageProvider=new ImageProvider;
    Backend backend(imageProvider);
    engine.rootContext()->setContextProperty("dataSql",&dataSql);
    dataSql.linkDataBase("test","127.0.0.1",3306,"root","123456");
    dataSql.createLogTable();
    engine.addImageProvider("live", imageProvider);
    engine.rootContext()->setContextProperty("imageHelper",&imageHelper);
    engine.rootContext()->setContextProperty("backend",&backend);
    engine.rootContext()->setContextProperty("cameraHelper",cameraHelper);

    // 仿真结束时写入日志
    QObject::connect(&backend, &Backend::simulationLogReady,
                     &dataSql, &DataSql::onSimulationFinished);

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    engine.loadFromModule("industrialAIDetect", "Main");

    return QGuiApplication::exec();
}
