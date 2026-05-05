#include <QtGlobal>
#include <QApplication>
#include <QIcon>
#include <QSslSocket>
#include <QMessageBox>
#include <QProcessEnvironment>
#include <QHostAddress>
#include <QUdpSocket>
#include <QtPlugin>
#include <QStringListModel>
#include <QQuickStyle>
#include <QQuickWindow>

#include "QUAVApplication.h"


int main(int argc, char *argv[])
{
    Q_IMPORT_PLUGIN(QGeoServiceProviderFactoryQGC)

    bool runUnitTests = false;          // Run unit tests

    QCoreApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
    QUAVApplication* app = new QUAVApplication(argc, argv, runUnitTests);

    app->m_initCommon();

    //-- Initialize Cache System
    getQUAVMapEngine()->init();

    int exitCode = 0;

    {
        if (!app->m_initForNormalAppBoot()) {            return -1;}
        exitCode = app->exec();
    }

    app->m_shutdown();
    delete app;

    //-- Shutdown Cache System
    destroyMapEngine();

//    qDebug() << "After app delete";

    return exitCode;
}
