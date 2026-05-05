#include "QUAVApplication.h"
#include "QUAVCorePlugin.h"
#include "QUAVOptions.h"
#include "QmlComponentInfo.h"

#include <QtQml/QQmlEngine>
#include <QtQml/QQmlContext>
#include <QtQml/QQmlApplicationEngine>

/// @file
///     @brief Core Plugin Interface for QGroundControl - Default Implementation
///     @author Gus Grubba <gus@auterion.com>

class QUAVCorePlugin_p
{
public:
    QUAVCorePlugin_p() {}

    ~QUAVCorePlugin_p()
    {
        if (defaultOptions) delete defaultOptions;
    }

    QUAVOptions* defaultOptions = nullptr;
    QVariantList analyzeList;
};


QUAVCorePlugin::QUAVCorePlugin(QUAVApplication *app, QUAVToolbox* toolbox)
    : QUAVTool(app, toolbox)
    , m_showTouchAreas(false)
    , m_showAdvancedUI(true)
{
    QQmlEngine::setObjectOwnership(this, QQmlEngine::CppOwnership);
    m_p = new QUAVCorePlugin_p;
}

QUAVCorePlugin::~QUAVCorePlugin()
{
    if (m_p){ delete m_p;}
}

void QUAVCorePlugin::setShowTouchAreas(bool show)
{
    if (show != m_showTouchAreas) {
        m_showTouchAreas = show;
        emit  showTouchAreasChanged(show);
    }
}

void QUAVCorePlugin::setShowAdvancedUI(bool show)
{
    if (show != m_showAdvancedUI) {
        m_showAdvancedUI = show;
        emit showAdvancedUIChanged(show);
    }
}

void QUAVCorePlugin::setToolbox(QUAVToolbox *toolbox)
{
    QUAVTool::setToolbox(toolbox);
    qmlRegisterUncreatableType<QUAVCorePlugin>    ("QUAVControl", 1, 0, "QUAVCorePlugin",    "Reference only");
    qmlRegisterUncreatableType<QUAVOptions>       ("QUAVControl", 1, 0, "QUAVOptions",       "Reference only");
}

QVariantList& QUAVCorePlugin::analyzePages()
{
    if (!m_p->analyzeList.count()) {
        m_p->analyzeList.append(
            QVariant::fromValue(
                new QmlComponentInfo(
                    tr("Log Download"),
                    QUrl::fromUserInput("qrc:/qml/LogDownloadPage.qml"),  QUrl::fromUserInput("qrc:/qmlimages/LogDownloadIcon")
                )
            )
        );
        m_p->analyzeList.append(
            QVariant::fromValue(
                new QmlComponentInfo(
                    tr("GeoTag Images"),
                    QUrl::fromUserInput("qrc:/qml/GeoTagPage.qml"),  QUrl::fromUserInput("qrc:/qmlimages/GeoTagIcon")
                )
            )
        );
        m_p->analyzeList.append(
            QVariant::fromValue(
                new QmlComponentInfo(
                    tr("MAVLink Console"),
                    QUrl::fromUserInput("qrc:/qml/MavlinkConsolePage.qml"), QUrl::fromUserInput("qrc:/qmlimages/MavlinkConsoleIcon")
                )
            )
        );
        m_p->analyzeList.append(
            QVariant::fromValue(
                new QmlComponentInfo(
                    tr("MAVLink Inspector"),
                    QUrl::fromUserInput("qrc:/qml/MavlinkInspectorPage.qml"), QUrl::fromUserInput("qrc:/qmlimages/MAVLinkInspector")
                )
            )
        );
        m_p->analyzeList.append(
            QVariant::fromValue(
                new QmlComponentInfo(
                    tr("Log Download"),
                    QUrl::fromUserInput("qrc:/qml/LogDownloadPage.qml"),  QUrl::fromUserInput("qrc:/qmlimages/LogDownloadIcon")
                )
            )
        );
        m_p->analyzeList.append(
            QVariant::fromValue(
                new QmlComponentInfo(
                    tr("Vibration"),
                    QUrl::fromUserInput("qrc:/qml/VibrationPage.qml"), QUrl::fromUserInput("qrc:/qmlimages/VibrationPageIcon")
                )
            )
        );
    }
    return m_p->analyzeList;
}

QUAVOptions* QUAVCorePlugin::options()
{
    if (!m_p->defaultOptions) {
        m_p->defaultOptions = new QUAVOptions(this);
    }
    return m_p->defaultOptions;
}

bool QUAVCorePlugin::overrideSettingsGroupVisibility(QString name)
{
    Q_UNUSED(name)
    return true;
}

bool QUAVCorePlugin::adjustSettingMetaData(const QString& settingsGroup, FactMetaData& metaData)
{
    return true;
}

void QUAVCorePlugin::paletteOverride(QString, QUAVPalette::PaletteColorInfo_t&)
{

}

QQmlApplicationEngine* QUAVCorePlugin::createQmlApplicationEngine(QObject* parent)
{
    QQmlApplicationEngine* qmlEngine = new QQmlApplicationEngine(parent);
    qmlEngine->addImportPath("qrc:/qml");
    return qmlEngine;
}

void QUAVCorePlugin::createRootWindow(QQmlApplicationEngine* qmlEngine)
{
    qmlEngine->load(QUrl(QStringLiteral("qrc:/qml/MainRootWindow.qml")));
}

QString QUAVCorePlugin::stableVersionCheckFileUrl() const
{
    return QString("https://s3-us-west-2.amazonaws.com/qgroundcontrol/latest/QGC.version.txt");
}


