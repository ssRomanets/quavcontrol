#pragma once

#include <QtQml/QQmlApplicationEngine>
#include <QtQuick/QQuickWindow>
#include <QtWidgets/QApplication>
#include <QTimer>
#include <QMetaObject>
#include <QTranslator>
#include <QLocale>
#include <QLibraryInfo>
#include <QRegularExpression>
#include <QRegularExpressionMatch>

#include "QUAVToolbox.h"
#include "QUAVMapEngine.h"

class QUAVApplication : public QApplication
{
    Q_OBJECT
public:
    QUAVApplication(int &argc, char* argv[], bool unitTesting);
    ~QUAVApplication();

    /// @brief Returns true if unit tests are being run
    bool runningUnitTests(void) const { return m_runningUnitTests;}

    /// Used to report a missing Parameter. Warning will be displayed to user. Method may be called multiple times.
    void reportMissingParameter(int componentId, const QString& name);

    /// @return true: Fake ui into showing mobile interface
    bool fakeMobile(void) const { return m_fakeMobile; }

    // Still working on getting rid of this and using dependency injection instead for everything
    QUAVToolbox* toolbox(void) { return m_toolbox; }

    void            setLanguage();
    QQuickWindow*   mainRootWindow();

public slots:
     /// You can connect to this slot to show a critical message box from a different thread.
     void criticalMessageBoxOnMainThread(const QString& title, const QString& msg);

     ///Save the specified telemetry Log
     void saveTelemetryLogOnMainThread(QString tempLogFile);

     /// Show modal application message to the user
     void showAppMessage(const QString& message, const QString& title = QString());

     /// Show modal application message to the user about the need for a reboot. Multiple messages will be supressed if they occur
     /// one after the other.
     void showRebootAppMessage(const QString& message, const QString& title = QString());

     void slotMapFullNameChanged(const QString& mapFullName);

public:
    // Although public, these methods are internal and should only be called by UnitTest code

    /// @brief Perform initialize which is common to both normal application running and unit tests.
    ///         Although public should only be called by main.
    void m_initCommon();

    /// @brief Initialize the application for normal application boot. Or in other words we are not going to run
    ///         unit tests. Although public should only be called by main.
    bool m_initForNormalAppBoot();

    /// @brief Initialize the application for normal application boot. Or in other words we are not going to run
    ///         unit tests. Although public should only be called by main.
    bool m_initForUnitTests();

    static QUAVApplication*  m_app;   ///< Our own singleton. Should be reference directly by quavApp

public:
    // Although public, these methods are internal and should only be called by UnitTest code

    /// Shutdown the application object
    void m_shutdown();

    bool m_checkTelemetrySavePath();

private slots:
    void m_missingParamsDisplay                     (void);
    void m_quavCurrentStableVersionDownloadComplete (QString remoteFile, QString localFile, QString errorMsg);
    bool m_parseVersionText                         (const QString& versionString, int& majorVersion, int& minorVersion, int& buildVersion);
    void m_showDelayedAppMessages                   (void);

private:
    QObject*    m_rootQmlObject          ();
    void        m_checkForNewVersion     ();

    bool                        m_runningUnitTests;                                  ///< true: running unit tests, false: normal app
    static const int            m_missingParamsDelayedDisplayTimerTimeout = 1000;
    QTimer                      m_missingParamsDelayedDisplayTimer;
    QList<QPair<int, QString>>  m_missingParams;

    QQmlApplicationEngine* m_qmlAppEngine        = nullptr;
    bool				   m_fakeMobile          = false;    ///< true: Fake ui into displaying mobile interface
    int                    m_majorVersion        = 0;
    int                    m_minorVersion        = 0;
    int                    m_buildVersion        = 0;
    QUAVToolbox*           m_toolbox             = nullptr;
    QQuickWindow*          m_mainRootWindow      = nullptr;
    QTranslator            m_quavTranslatorSourceCode; ///< translations for source code C++/Qml
    QTranslator            m_quavTranslatorJSON;       ///< translations for json files
    QTranslator            m_quavTranslatorQtLibs;     ///< tranlsations for Qt libraries
    QLocale                m_locale;

    QList<QPair<QString, QString>> m_delayedAppMessages;
};

/// @brief Returns the QUAVApplication object singleton.
QUAVApplication* quavApp(void);
