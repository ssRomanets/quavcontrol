#include "AppSettings.h"
#include "QUAVApplication.h"

// Release languages are 90%+ complete
QList<int> AppSettings::m_rgReleaseLanguages = {
    QLocale::AnyLanguage,
    QLocale::Chinese,
    QLocale::English,
    QLocale::Korean,
    QLocale::Azerbaijani
};

// Partial languages are 40%+ complete
QList<int> AppSettings::m_rgPartialLanguages = {
    QLocale::German,
    QLocale::Turkish
};

const char* AppSettings::telemetryFileExtension = "tlog";

const char* AppSettings::telemetryDirectory = QT_TRANSLATE_NOOP("AppSettings", "Telemetry");

DECLARE_SETTINGGROUP(App, "") {}

DECLARE_SETTINGSFACT(AppSettings, telemetrySave)
DECLARE_SETTINGSFACT(AppSettings, telemetrySaveNotArmed)

DECLARE_SETTINGSFACT(AppSettings, virtualJoystick)
DECLARE_SETTINGSFACT(AppSettings, appFontPointSize)
DECLARE_SETTINGSFACT(AppSettings, savePath)
DECLARE_SETTINGSFACT(AppSettings, mapboxToken)
DECLARE_SETTINGSFACT(AppSettings, mapboxAccount)
DECLARE_SETTINGSFACT(AppSettings, mapboxStyle)

DECLARE_SETTINGSFACT(AppSettings, esriToken)
DECLARE_SETTINGSFACT(AppSettings, customURL)
DECLARE_SETTINGSFACT(AppSettings, vworldToken)
DECLARE_SETTINGSFACT(AppSettings, disableAllPersistence)
DECLARE_SETTINGSFACT(AppSettings, forwardMavlink)

DECLARE_SETTINGSFACT_NO_FUNC(AppSettings, qLocaleLanguage)
{
    if (!m_qLocaleLanguageFact) {
        m_qLocaleLanguageFact = m_createSettingsFact(qLocaleLanguageName);
        connect(m_qLocaleLanguageFact, &Fact::rawValueChanged, this, &AppSettings::m_qLocaleLanguageChanged);

        FactMetaData* metaData          = m_qLocaleLanguageFact->metaData();
        QStringList   rgOriginalStrings = metaData->enumStrings();
        QVariantList  rgOriginalValues  = metaData->enumValues();
        QStringList   rgUpdatedStrings;
        QVariantList  rgUpdatedValues;

        // All builds contains released and partial languages
        for (int i=0; i<rgOriginalStrings.count(); i++) {
            if (m_rgReleaseLanguages.contains(rgOriginalValues[i].toInt())) {
                rgUpdatedStrings.append(rgOriginalStrings[i]);
                rgUpdatedValues.append(rgOriginalValues[i]);
            }
        }
        for (int i=0; i<rgOriginalStrings.count(); i++) {
            if (m_rgPartialLanguages.contains(rgOriginalValues[i].toInt())) {
                rgUpdatedStrings.append(rgOriginalStrings[i] + AppSettings::tr(" (Partial)"));
                rgUpdatedValues.append(rgOriginalValues[i].toInt());
            }
        }
#ifdef DAILY_BUILD
        // Only daily builds include full set
        for (int i=0; i<rgOriginalStrings.count(); i++) {
            int languageId = rgOriginalValues[i].toInt();
            if (!m_rgReleaseLanguages.contains(languageId)  || !m_rgPartialLanguages.contains(languageId)) {
                rgUpdatedStrings.append(rgOriginalStrings[i] + AppSettings::tr(" (Test only)"));
                rgUpdatedValues.append(rgOriginalValues[i].toInt());
            }
        }
#endif
        metaData->setEnumInfo(rgUpdatedStrings, rgUpdatedValues);
    }
    return m_qLocaleLanguageFact;
}

QString AppSettings::telemetrySavePath(void)
{
    QString path = savePath()->rawValue().toString();
    if (!path.isEmpty() && QDir(path).exists()) {
        QDir dir(path);
        return dir.filePath(telemetryDirectory);
    }
    return QString();
}

void AppSettings::m_qLocaleLanguageChanged()
{
    quavApp()->setLanguage();
}

/// Hack to provide language settings as early in the boot process as possible. Must be known
/// prior to loading any json files.
QLocale::Language AppSettings::m_qLocaleLanguageID(void)
{
    QSettings settings;

    if (settings.childKeys().contains("language")) {
        // We need to convert to the new settings key/values
#if 0
        // Old vales
        "enumStrings":      "System,български (Bulgarian),中文 (Chinese),Nederlands (Dutch),English,Suomi (Finnish),Français (French),Deutsche (German),Ελληνικά (Greek), עברית (Hebrew),Italiano (Italian),日本語 (Japanese),한국어 (Korean),Norsk (Norwegian),Polskie (Polish),Português (Portuguese),Pусский (Russian),Español (Spanish),Svenska (Swedish),Türk (Turkish),Azerbaijani (Azerbaijani)",
        "enumValues":       "0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20",
#endif
        static QList<int> rgNewValues = { 0,20,25,30,31,36,37,42,43,48,58,59,66,85,90,91,96,111,114,125,15 };

        int oldValue = settings.value("language").toInt();
        settings.setValue(qLocaleLanguageName, rgNewValues[oldValue]);
        settings.remove("language");
    }

    QLocale::Language id = settings.value(qLocaleLanguageName, QLocale::AnyLanguage).value<QLocale::Language>();
    if (id == QLocale::AnyLanguage) {
#ifndef DAILY_BUILD
        // Stable builds only support released and partial languages
        if (!_rgReleaseLanguages.contains(id) && _rgPartialLanguages.contains(id)) {
            id = QLocale::English;
        }
#endif
    }

    return id;
}
