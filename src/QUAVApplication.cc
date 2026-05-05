#include "QUAVApplication.h"
#include "SettingsManager.h"
#include "FactSystem/ParameterManager.h"
#include "AppSettings.h"
#include "ScreenToolsController.h"
#include "QUAVCorePlugin.h"
#include "QUAVControlQmlGlobal.h"
#include "QUAVPalette.h"
#include "QUAVMapPalette.h"
#include "QUAVFileDownload.h"
#include "AppSettings.h"
#include "Vehicle/HealthAndArmingCheckReport.h"
#include "AnalyzeView/MAVLinkInspectorController.h"
#include "VehicleSetup/FirmwareUpgradeController.h"

#include <QFile>
#include <QRegularExpression>
#include <QFontDatabase>
#include <QQuickWindow>
#include <QQuickImageProvider>
#include <QQuickStyle>

#include <QtQml/QQmlEngine>
#include <QtQml/QJSEngine>

#include <iostream>

static QObject* quavcontrolQmlGlobalSingletonFactory(QQmlEngine*, QJSEngine*)
{
    // We create this object as a QGCTool even though it isn't in the toolbox
    QUAVControlQmlGlobal* qmlGlobal = new QUAVControlQmlGlobal(quavApp(), quavApp()->toolbox());
    qmlGlobal->setToolbox(quavApp()->toolbox());
    return qmlGlobal;
}

QUAVApplication* QUAVApplication::m_app = nullptr;

static QObject* screenToolsControllerSingletonFactory(QQmlEngine*, QJSEngine*)
{
    ScreenToolsController* screenToolsController = new ScreenToolsController;
    return screenToolsController;
}

QUAVApplication::QUAVApplication(int &argc, char* argv[], bool unitTesting)
    : QApplication          (argc, argv)
    , m_runningUnitTests     (unitTesting)
{
    m_app = this;

    // Set up timer for delayed missing fact display
    m_missingParamsDelayedDisplayTimer.setSingleShot(true);
    m_missingParamsDelayedDisplayTimer.setInterval(m_missingParamsDelayedDisplayTimerTimeout);
    connect(&m_missingParamsDelayedDisplayTimer, &QTimer::timeout, this, &QUAVApplication::m_missingParamsDisplay);

    m_toolbox = new QUAVToolbox(this);
    m_toolbox->setChildToolboxes();

    m_checkForNewVersion();
}

void QUAVApplication::setLanguage()
{
    m_locale = QLocale::system();
//    qDebug() << "System reported locale:"
//             << m_locale << "; Name"
//             << m_locale.name() << "; Preffered (used in maps): "
//             << (QLocale::system().uiLanguages().length() > 0 ? QLocale::system().uiLanguages()[0] : "None");

    QLocale::Language possibleLocale = AppSettings::m_qLocaleLanguageID();
    if (possibleLocale != QLocale::AnyLanguage) {
        m_locale = QLocale(possibleLocale);
    }
    //-- We have specific fonts for Korean
    if (m_locale == QLocale::Korean) {
        if (QFontDatabase::addApplicationFont(":/fonts/NanumGothic-Regular") < 0) { }
        if (QFontDatabase::addApplicationFont(":/fonts/NanumGothic-Bold")< 0) {}
    }

    m_app->removeTranslator(&m_quavTranslatorJSON);
    m_app->removeTranslator(&m_quavTranslatorSourceCode);
    m_app->removeTranslator(&m_quavTranslatorQtLibs);

    if (m_locale.name() != "en_US") {
        QLocale::setDefault(m_locale);
        if(m_quavTranslatorQtLibs.load("qt_" + m_locale.name(), QLibraryInfo::location(QLibraryInfo::TranslationsPath))) {
            m_app->installTranslator(&m_quavTranslatorQtLibs);
        } else { }

        if(m_quavTranslatorSourceCode.load(m_locale, QLatin1String("qgc_source_"), "", ":/i18n")) {
            m_app->installTranslator(&m_quavTranslatorSourceCode);
        } else {}

        if(m_quavTranslatorJSON.load(m_locale, QLatin1String("qgc_json_"), "", ":/i18n")) {
            m_app->installTranslator(&m_quavTranslatorJSON);
        } else { }
    }

    if (m_qmlAppEngine) m_qmlAppEngine->retranslate();
}

void QUAVApplication::m_shutdown()
{
    // Close out all Qml before we delete toolbox. This way we don't get all sorts of null reference complaints from Qml.
    delete m_qmlAppEngine;
    delete m_toolbox;
}

bool QUAVApplication::m_checkTelemetrySavePath()
{
    QString saveDirPath = m_toolbox->settingsManager()->appSettings()->telemetrySavePath();
    if (saveDirPath.isEmpty()) {
        QString error = tr("Unable to save telemetry log. Application save directory is not set.");
        showAppMessage(error);
        return false;
    }

    QDir saveDir(saveDirPath);
    if (!saveDir.exists()) {
        QString error = tr("Unable to save telemetry log. Telemetry save directory \"%1\" does not exist.").arg(saveDirPath);
        showAppMessage(error);
        return false;
    }
    return true;
}

void QUAVApplication::reportMissingParameter(int componentId, const QString& name)
{
    QPair<int, QString> missingParam(componentId, name);
    if (!m_missingParams.contains(missingParam)) { m_missingParams.append(missingParam);}
    m_missingParamsDelayedDisplayTimer.start();
}

QUAVApplication::~QUAVApplication()
{
    // Place shutdown code in m_shutdown
    m_app = nullptr;
}

void QUAVApplication::m_initCommon()
{
    static const char* kRefOnly          = "Reference only";
    static const char* kQUAVControl      = "QUAVControl";
    static const char* kQUAVControllers  = "QUAVControl.Controllers";
    static const char* kQUAVVehicle      = "QUAVControl.Vehicle";

    qmlRegisterType<QUAVPalette>("QUAVControl.Palette",1,0,"QUAVPalette");
    qmlRegisterType<QUAVMapPalette>("QUAVControl.Palette",1,0,"QUAVMapPalette");

    qmlRegisterUncreatableType<ParameterManager>          (kQUAVVehicle, 1, 0, "ParameterManager",           kRefOnly);
    qmlRegisterUncreatableType<HealthAndArmingCheckReport>(kQUAVVehicle, 1, 0, "HealthAndArmingCheckReport", kRefOnly);

    qmlRegisterType<FirmwareUpgradeController> (kQUAVControllers, 1, 0, "FirmwareUpgradeController");
    qmlRegisterType<MAVLinkInspectorController>(kQUAVControllers, 1, 0, "MAVLinkInspectorController");

    // Register Qml Singletons
    qmlRegisterSingletonType<QUAVControlQmlGlobal> (kQUAVControl,                          1, 0, kQUAVControl, quavcontrolQmlGlobalSingletonFactory);
    qmlRegisterSingletonType<ScreenToolsController>("QUAVControl.ScreenToolsController",   1, 0, "ScreenToolsController",  screenToolsControllerSingletonFactory);
}

bool QUAVApplication::m_initForNormalAppBoot()
{
    m_qmlAppEngine = toolbox()->corePlugin()->createQmlApplicationEngine(this);
    toolbox()->corePlugin()->createRootWindow(m_qmlAppEngine);

    QQuickWindow* rootWindow = quavApp()->mainRootWindow();
    if (rootWindow) {}

    return true;
}

bool QUAVApplication::m_initForUnitTests()
{
    return true;
}

/// @brief Returns the QUAVApplication object singleton.
QUAVApplication* quavApp(void)
{
    return QUAVApplication::m_app;
}

void QUAVApplication::criticalMessageBoxOnMainThread(const QString& title, const QString& msg)
{
    showAppMessage(msg);
}

void QUAVApplication::saveTelemetryLogOnMainThread(QString tempLogfile)
{
    // The vehicle is gone now and we are shutting down so we need to use a message box for errors to hold shutdown and show the error
    if (m_checkTelemetrySavePath()) {
        QString saveDirPath = m_toolbox->settingsManager()->appSettings()->telemetrySavePath();
        QDir saveDir(saveDirPath);

        QString nameFormat("%1%2.%3");
        QString dtFormat("yyyy-MM-dd hh-mm-ss");

        int tryIndex = 1;
        QString saveFileName = nameFormat.arg(
            QDateTime::currentDateTime().toString(dtFormat)
        ).arg(QStringLiteral("")).arg(toolbox()->settingsManager()->appSettings()->telemetryFileExtension);

        while (saveDir.exists(saveFileName)) {
            saveFileName = nameFormat.arg(
                QDateTime::currentDateTime().toString(dtFormat)
            ).arg(QStringLiteral(".%1").arg(tryIndex++)).arg(toolbox()->settingsManager()->appSettings()->telemetryFileExtension);
        }

        QString saveFilePath = saveDir.absoluteFilePath(saveFileName);

        QFile tempFile(tempLogfile);
        if (!tempFile.copy(saveFilePath)) {
            QString error = tr("Unable to save telemetry log. Error copying telemetry to '%1': '%2'.")
            .arg(saveFilePath).arg(tempFile.errorString());
            showAppMessage(error);
        }
    }
    QFile::remove(tempLogfile);
}

/// Called when the delay timer fires to show the missing parameters warning
void QUAVApplication::m_missingParamsDisplay(void)
{
    if (m_missingParams.count()) {
        QString params;
        for (QPair<int, QString>& missingParam: m_missingParams) {
            QString param = QStringLiteral("%1:%2").arg(missingParam.first).arg(missingParam.second);
            if (params.isEmpty()) {
                params += param;
            } else {
                params += QStringLiteral(", %1").arg(param);
            }
        }
        m_missingParams.clear();

        showAppMessage(tr("Parameters are missing from firmware. You may be running a version of firmware which is not fully supported or your firmware has a bug in it. Missing params: %1").arg(params));
    }
}

QObject* QUAVApplication::m_rootQmlObject()
{
    if (m_qmlAppEngine && m_qmlAppEngine->rootObjects().size())  return m_qmlAppEngine->rootObjects()[0];
    return nullptr;
}

void QUAVApplication::showAppMessage(const QString& message, const QString& title)
{
    QString dialogTitle = title.isEmpty() ? applicationName() : title;

    QObject* rootQmlObject = m_rootQmlObject();
    if (rootQmlObject) {
        QVariant varReturn;

        QVariant varMessage = QVariant::fromValue(message);
        QMetaObject::invokeMethod(
            m_rootQmlObject(), "m_showMessageDialog",
            Q_RETURN_ARG(QVariant, varReturn), Q_ARG(QVariant, dialogTitle),  Q_ARG(QVariant, varMessage)
        );
    } else if (runningUnitTests()) {
        // Unit tests can run without UI
        qDebug() << "QUAVApplication::showAppMessage unittest title:message" << dialogTitle << message;
    } else {
        // UI isn't ready yet
        m_delayedAppMessages.append(QPair<QString, QString>(dialogTitle, message));
        QTimer::singleShot(200, this, &QUAVApplication::m_showDelayedAppMessages);
    }
}

void QUAVApplication::showRebootAppMessage(const QString& message, const QString& title)
{
    static QTime lastRebootMessage;

    QTime currentTime  = QTime::currentTime();
    QTime previousTime = lastRebootMessage;
    lastRebootMessage = currentTime;

    if (previousTime.isValid() && previousTime.msecsTo(currentTime) < 60 * 1000 * 2) {
        // Debounce reboot messages
        return;
    }

    showAppMessage(message, title);
}

void QUAVApplication::m_showDelayedAppMessages (void)
{
    if (m_rootQmlObject()) {
        for (const QPair<QString, QString>& appMsg: m_delayedAppMessages) {
            showAppMessage(appMsg.second, appMsg.first);
        }
        m_delayedAppMessages.clear();
    } else {
        QTimer::singleShot(200, this, &QUAVApplication::m_showDelayedAppMessages);
    }
}

QQuickWindow* QUAVApplication::mainRootWindow()
{
    if(!m_mainRootWindow) {
        QObject* rootQmlObject = m_rootQmlObject();
        QObject::connect(
            rootQmlObject, SIGNAL(signalMapFullNameChanged(const QString&)),
            this, SLOT(slotMapFullNameChanged(const QString&))
        );
        m_mainRootWindow = qobject_cast<QQuickWindow*>(rootQmlObject);
    }
    return m_mainRootWindow;
}

void QUAVApplication::m_checkForNewVersion()
{
    if (!m_runningUnitTests) {

        if (m_parseVersionText("v4.4.5-4-g940892095"/*applicationVersion()*/, m_majorVersion, m_minorVersion, m_buildVersion))
        {
            QString versionCheckFile = toolbox()->corePlugin()->stableVersionCheckFileUrl();
            if (!versionCheckFile.isEmpty()) {

                QUAVFileDownload* download = new QUAVFileDownload(this);
                connect(download, &QUAVFileDownload::downloadComplete, this, &QUAVApplication::m_quavCurrentStableVersionDownloadComplete);
                download->download(versionCheckFile);
            }
        }
    }
}

void QUAVApplication::m_quavCurrentStableVersionDownloadComplete(QString , QString localFile, QString errorMsg)
{
    if (errorMsg.isEmpty()) {
        QFile versionFile(localFile);
        if (versionFile.open(QIODevice::ReadOnly)) {
            QTextStream textStream(&versionFile);
            QString version = textStream.readLine();

            qDebug()<< version;

            int majorVersion, minorVersion, buildVersion;
            if (m_parseVersionText(version, majorVersion, minorVersion, buildVersion)) {

                if (
                    m_majorVersion < majorVersion ||
                    (m_majorVersion == majorVersion && m_minorVersion < minorVersion) ||
                    (m_majorVersion == majorVersion && m_minorVersion == minorVersion && m_buildVersion < buildVersion)
                ) {
                    showAppMessage(
                        tr("There is a newer version of %1 available. You can download it from %2.")
                        .arg(applicationName()).arg(toolbox()->corePlugin()->stableDownloadLocation()),
                        tr("New Version Available")
                    );
                }
            }
        }
    } else {
        qDebug()<<"Download QUAV stable version failed"<<errorMsg;
    }
    sender()->deleteLater();
}

bool QUAVApplication::m_parseVersionText(const QString& versionString, int& majorVersion, int& minorVersion, int& buildVersion)
{
    QRegularExpression regExp("v(\\d+)\\.(\\d+)\\.(\\d+)");
    QRegularExpressionMatch match = regExp.match(versionString);

    if (match.hasMatch() && match.lastCapturedIndex() >= 3) {
        majorVersion = match.captured(1).toInt();
        minorVersion = match.captured(2).toInt();
        buildVersion = match.captured(3).toInt();
        return true;
    }
    return false;
}

void QUAVApplication::slotMapFullNameChanged(const QString& mapFullName)
{
    getQUAVMapEngine()->setFullMapName(mapFullName);
}
