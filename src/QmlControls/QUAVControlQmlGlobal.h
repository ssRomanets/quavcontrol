#ifndef QUAVCONTROLQMLGLOBAL_H
#define QUAVCONTROLQMLGLOBAL_H

#include <QtPositioning/qgeopositioninfosource.h>
#include <QSettings>
#include <QTimer>

#include "QUAVToolbox.h"
#include "QUAVApplication.h"
#include "QUAVCorePlugin.h"
#include "QUAVPalette.h"
#include "PositionManager.h"

#include "Vehicle/MultiVehicleManager.h"
#include "VideoManager/VideoManager.h"

class QUAVControlQmlGlobal : public QUAVTool
{
    Q_OBJECT

public:
    QUAVControlQmlGlobal(QUAVApplication* app, QUAVToolbox* toolbox);
    ~QUAVControlQmlGlobal();

    Q_PROPERTY(QString              appName              READ   appName                CONSTANT)
    Q_PROPERTY(MultiVehicleManager* multiVehicleManager  READ   multiVehicleManager    CONSTANT)
    Q_PROPERTY(QUAVPositionManager* quavPositionManager  READ   quavPositionManager    CONSTANT)
    Q_PROPERTY(VideoManager*        videoManager         READ   videoManager           CONSTANT)
    Q_PROPERTY(SettingsManager*     settingsManager      READ   settingsManager        CONSTANT)
    Q_PROPERTY(QUAVCorePlugin*      corePlugin           READ   corePlugin             CONSTANT)
    Q_PROPERTY(QUAVPalette*         globalPalette        MEMBER m_globalPalette        CONSTANT)
    Q_PROPERTY(QGeoCoordinate       flightMapPosition    READ   flightMapPosition      WRITE setFlightMapPosition NOTIFY flightMapPositionChanged)
    Q_PROPERTY(double               flightMapZoom        READ   flightMapZoom          WRITE setFlightMapZoom     NOTIFY flightMapZoomChanged)
    Q_PROPERTY(double               flightMapInitialZoom MEMBER m_flightMapInitialZoom CONSTANT) ///< Zoom level to use when either gcs or vehicle shows up for first time

    Q_PROPERTY(qreal                zOrderTopMost        READ zOrderTopMost            CONSTANT)
    Q_PROPERTY(qreal                zOrderWidgets        READ zOrderWidgets            CONSTANT)

    QString              appName            () { return quavApp()->applicationName();}
    MultiVehicleManager* multiVehicleManager() { return m_multiVehicleManager;}
    QUAVPositionManager* quavPositionManager() { return m_quavPositionManager;}
    VideoManager*        videoManager       () { return m_videoManager;       }
    QUAVCorePlugin*      corePlugin         () { return m_corePlugin;         }
    SettingsManager*     settingsManager    () { return m_settingsManager;    }

    static QGeoCoordinate flightMapPosition () {return m_coord;}
    static double         flightMapZoom     () {return m_zoom;}

    qreal zOrderTopMost () {return 1000;}
    qreal zOrderWidgets () {return 100;}

    void setFlightMapPosition (QGeoCoordinate& coordinate);
    void setFlightMapZoom     (double          zoom);

    // Overrides from QUAVTool
    virtual void setToolbox(QUAVToolbox* toolbox);

signals:
    void flightMapPositionChanged (QGeoCoordinate flightMapPosition);
    void flightMapZoomChanged     (double flightMapZoom);

private:
    double               m_flightMapInitialZoom = 17.0;
    MultiVehicleManager* m_multiVehicleManager  = nullptr;
    QUAVPositionManager* m_quavPositionManager  = nullptr;
    VideoManager*        m_videoManager         = nullptr;
    QUAVCorePlugin*      m_corePlugin           = nullptr;
    SettingsManager*     m_settingsManager      = nullptr;
    QUAVPalette*         m_globalPalette        = nullptr;

    static const char*   m_flightMapPositionSettingsGroup;
    static const char*   m_flightMapPositionLatitudeSettingsKey;
    static const char*   m_flightMapPositionLongitudeSettingsKey;
    static const char*   m_flightMapZoomSettingsKey;

    static QGeoCoordinate m_coord;
    static double         m_zoom;
    QTimer                m_flightMapPositionSettledTimer;
};

#endif // QUAVCONTROLQMLGLOBAL_H
