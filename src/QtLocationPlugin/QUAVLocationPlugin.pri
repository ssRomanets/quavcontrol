################################################################################
#
# (c) 2009-2020 QGROUNDCONTROL PROJECT <http://www.qgroundcontrol.org>
#
# QGroundControl is licensed according to the terms in the file
# COPYING.md in the root of the source code directory.
#
################################################################################

QT  += location-private positioning-private network

INCLUDEPATH += $$QT.location.includes

HEADERS += \
    $$PWD/ElevationMapProvider.h \
    $$PWD/EsriMapProvider.h \
    $$PWD/GenericMapProvider.h \
    $$PWD/GoogleMapProvider.h \
    $$PWD/MapboxMapProvider.h \
    $$PWD/QGeoMapReplyQUAV.h \
    $$PWD/QUAVMapEngine.h \
    $$PWD/QUAVMapEngineData.h \
    $$PWD/QUAVMapUrlEngine.h \
    $$PWD/QUAVTileCacheWorker.h \
    $$PWD/QGeoCodeReplyQUAV.h \
    $$PWD/QGeoCodingManagerEngineQUAV.h \
    $$PWD/QGeoServiceProviderPluginQUAV.h \
    $$PWD/QGeoTileFetcherQUAV.h \
    $$PWD/QGeoTiledMappingManagerEngineQUAV.h \
    $$PWD/MapProvider.h \
    $$PWD/BingMapProvider.h \


SOURCES += \
    $$PWD/ElevationMapProvider.cpp \
    $$PWD/EsriMapProvider.cpp \
    $$PWD/GenericMapProvider.cpp \
    $$PWD/GoogleMapProvider.cpp \
    $$PWD/MapboxMapProvider.cpp \
    $$PWD/QGeoMapReplyQUAV.cpp \
    $$PWD/QUAVMapEngine.cpp \
    $$PWD/QUAVMapUrlEngine.cpp \
    $$PWD/QUAVTileCacheWorker.cpp \
    $$PWD/QGeoCodeReplyQUAV.cpp \
    $$PWD/QGeoCodingManagerEngineQUAV.cpp \
    $$PWD/QGeoServiceProviderPluginQUAV.cpp \
    $$PWD/QGeoTileFetcherQUAV.cpp \
    $$PWD/QGeoTiledMappingManagerEngineQUAV.cpp \
    $$PWD/MapProvider.cpp \
    $$PWD/BingMapProvider.cpp \

OTHER_FILES += \
    $$PWD/quav_maps_plugin.json
