#pragma once

#include "QUAVToolbox.h"
#include "QUAVPalette.h"
#include "FactSystem/FactMetaData.h"
#include "QUAVOptions.h"

#include <QVariantList>
#include <QtQml/QQmlApplicationEngine>
#include <QObject>
#include <QGeoPositionInfoSource>

/// @file
/// @brief Core Plugin Interface for QGroundControl
/// @author Gus Grubba <gus@auterion.com>

class QUAVApplication;
class QUAVCorePlugin_p;

class QUAVCorePlugin : public QUAVTool
{
    Q_OBJECT
public:
    QUAVCorePlugin(QUAVApplication* app, QUAVToolbox* toolbox);
    ~QUAVCorePlugin();

    Q_PROPERTY(QVariantList analyzePages READ analyzePages NOTIFY analyzePagesChanged )
    Q_PROPERTY(QUAVOptions* options      READ options      CONSTANT)

    Q_PROPERTY(bool showTouchAreas      READ showTouchAreas      WRITE setShowTouchAreas NOTIFY showTouchAreasChanged)
    Q_PROPERTY(bool showAdvancedUI      READ showAdvancedUI      WRITE setShowAdvancedUI NOTIFY showAdvancedUIChanged)

    /// The list of pages/buttons under the Analyze Menu
    /// @return A list of QmlPageInfo
    virtual QVariantList& analyzePages();

    /// Global options
    /// @return An instance of QGCOptions
    QUAVOptions* options();

    /// Allows the core plugin to override the visibility for a settings group
    ///     @param name - SettingsGroup name
    /// @return true: Show settings ui, false: Hide settings ui
    virtual bool overrideSettingsGroupVisibility(QString name);

    /// Allows the core plugin to override the setting meta data before the setting fact is created.
    ///     @param settingsGroup - QSettings group which contains this item
    ///     @param metaData - MetaData for setting fact
    /// @return true: Setting should be visible in ui, false: Setting should not be shown in ui
    virtual bool adjustSettingMetaData(const QString& settingsGroup, FactMetaData& metaData);

    /// @return An instance of an alternate position source (or NULL if not available)
    virtual QGeoPositionInfoSource* createPositionSource(QObject* parent) { return nullptr;}

    /// Allows a plugin to override the specified color name from the palette
    virtual void paletteOverride(QString colorName, QUAVPalette::PaletteColorInfo_t& colorInfo);

    /// Allows the plugin to override or get access to the QmlApplicationEngine to do things like add import
    /// path or stuff things into the context prior to window creation.
    virtual QQmlApplicationEngine* createQmlApplicationEngine(QObject* parent);

    /// Allows the plugin to override the creation of the root (native) window.
    virtual void createRootWindow(QQmlApplicationEngine* qmlEngine);

    /// Returns the url to download the stable version check file. Return QString() to indicate no version check should be performed.
    /// Default QGC mainline implemenentation returns QGC Stable file location. Default QGC custom build code returns QString().
    /// Custom builds can override to turn on and provide their own location.
    /// The contents of this file should be a single line in the form:
    ///     v3.4.4
    /// This indicates the latest stable version number.
    virtual QString stableVersionCheckFileUrl() const;

    /// Returns the user visible url to show user where to download new stable builds from.
    /// Custom builds must override to provide their own location.
    virtual QString stableDownloadLocation() const { return QString("qgroundcontrol.com");}

    bool showTouchAreas() const { return m_showTouchAreas; }
    bool showAdvancedUI() const { return m_showAdvancedUI; }
    void setShowTouchAreas (bool show);
    void setShowAdvancedUI(bool show);

    // Override from QGCTool
    void                            setToolbox              (QUAVToolbox* toolbox);

signals:
    void analyzePagesChanged   ();
    void showTouchAreasChanged (bool showTouchAreas);
    void showAdvancedUIChanged (bool showAdvancedUI);

protected:
    bool m_showTouchAreas;
    bool m_showAdvancedUI;

private:
    QUAVCorePlugin_p* m_p;
};
