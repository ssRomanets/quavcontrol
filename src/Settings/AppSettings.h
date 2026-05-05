#pragma once

#include <QLocale>
#include "SettingsGroup.h"

/// Application Settings
class AppSettings : public SettingsGroup
{
    Q_OBJECT

public:
    AppSettings(QObject* parent = nullptr);

    DEFINE_SETTING_NAME_GROUP()

    DEFINE_SETTINGFACT(telemetrySave)
    DEFINE_SETTINGFACT(telemetrySaveNotArmed)

    DEFINE_SETTINGFACT(virtualJoystick)
    DEFINE_SETTINGFACT(appFontPointSize)

    DEFINE_SETTINGFACT(savePath)

    DEFINE_SETTINGFACT(mapboxToken)
    DEFINE_SETTINGFACT(mapboxAccount)
    DEFINE_SETTINGFACT(mapboxStyle)

    DEFINE_SETTINGFACT(esriToken)
    DEFINE_SETTINGFACT(customURL)
    DEFINE_SETTINGFACT(vworldToken)
    DEFINE_SETTINGFACT(qLocaleLanguage)
    DEFINE_SETTINGFACT(disableAllPersistence)
    DEFINE_SETTINGFACT(forwardMavlink)

    Q_PROPERTY(QString telemetrySavePath READ telemetrySavePath NOTIFY savePathsChanged)

    Q_PROPERTY(QString telemetryFileExtension MEMBER telemetryFileExtension CONSTANT)

    QString telemetrySavePath ();

    // Application wide file extensions
    static const char* telemetryFileExtension;

    // Child directories of savePath for specific file types
    static const char* telemetryDirectory;

    // Returns the current qLocaleLanguage setting bypassing the standard SettingsGroup path. This should only be used
    // by QGCApplication::setLanguage to query the language setting as early in the boot process as possible.
    // Specfically prior to any JSON files being loaded such that JSON file can be translated. Also since this
    // is a one-off mechanism custom build overrides for language are not currently supported.
    static QLocale::Language m_qLocaleLanguageID(void);

signals:
    void savePathsChanged();

private slots:
    void m_qLocaleLanguageChanged();

private:
    static QList<int> m_rgReleaseLanguages;
    static QList<int> m_rgPartialLanguages;
};









