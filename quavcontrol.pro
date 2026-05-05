################################################################################
#
# (c) 2009-2020 QGROUNDCONTROL PROJECT <http://www.qgroundcontrol.org>
#
# QGroundControl is licensed according to the terms in the file
# COPYING.md in the root of the source code directory.
#
################################################################################

QMAKE_PROJECT_DEPTH = 0 # undocumented qmake flag to force absolute paths in makefiles

# These are disabled until proven correct
DEFINES += QUAV_GST_TAISYNC_DISABLEDЕ
DEFINES += QUAV_GST_MICROHARD_DISABLED

exists($${OUT_PWD}/quavcontrol.pro) {
    error("You must use shadow build (e.g. mkdir build; cd build; qmake ../quavcontrol.pro).")
}

message(Qt version $$[QT_VERSION])

!contains(CONFIG, DISABLE_QT_VERSION_CHECK) {
    !equals(QT_MAJOR_VERSION, 5) | !equals(QT_MINOR_VERSION, 15) {
        error("Unsupported Qt version, 5.15 is required")
    }
}

include(QUAVCommon.pri)

TARGET   = QUAVControl
TEMPLATE = app
QGCROOT  = $$PWD

QML_IMPORT_PATH += $$PWD/src/QmlControls

#
# OS Specific settings
#

MacBuild {
    QMAKE_INFO_PLIST    = Custom-Info.plist
    ICON                = $${SOURCE_DIR}/resources/icons/macx.icns
    OTHER_FILES        += Custom-Info.plist
    LIBS               += -framework ApplicationServices
}

WindowsBuild {
    RC_ICONS = resources/icons/qgroundcontrol.ico
    CONFIG += resources_big
}

#
# Branding
#

QUAV_APP_NAME        = "QGroundControl"
QUAV_ORG_NAME        = "QGroundControl.org"
QUAV_ORG_DOMAIN      = "org.qgroundcontrol"
QUAV_APP_DESCRIPTION = "Open source ground control app provided by QGroundControl dev team"
QUAV_APP_COPYRIGHT   = "Copyright (C) 2019 QGroundControl Development Team. All rights reserved."

WindowsBuild {
    QUAV_INSTALLER_SCRIPT        = "$$SOURCE_DIR\\deploy\\windows\\nullsoft_installer.nsi"
    QUAV_INSTALLER_ICON          = "$$SOURCE_DIR\\deploy\\windows\\WindowsQGC.ico"
    QUAV_INSTALLER_HEADER_BITMAP = "$$SOURCE_DIR\\deploy\\windows\\installheader.bmp"
    QUAV_INSTALLER_DRIVER_MSI    = "$$SOURCE_DIR\\deploy\\windows\\driver.msi"
}

# Load additional config flags from user_config.pri
exists(user_config.pri):infile(user_config.pri, CONFIG) {
    CONFIG += $$fromfile(user_config.pri, CONFIG)
    message($$sprintf("Using user-supplied additional config: '%1' specified in user_config.pri", $$fromfile(user_config.pri, CONFIG)))
}

#
# Custom Build
#
# QGC will create a "CUSTOMCLASS" object (exposed by your custom build
# and derived from QGCCorePlugin).
# This is the start of allowing custom Plugins, which will eventually use a
# more defined runtime plugin architecture and not require a QGC project
# file you would have to keep in sync with the upstream repo.
#

# This allows you to ignore the custom build even if the custom build
# is present. It's useful to run "regular" builds to make sure you didn't
# break anything.

contains (CONFIG, QUAV_DISABLE_CUSTOM_BUILD) {
    message("Disable custom build override")
} else {
    exists($$PWD/custom/custom.pri) {
        message("Found custom build")
        CONFIG  += CustomBuild
        DEFINES += QUAV_CUSTOM_BUILD
        # custom.pri must define:
        # CUSTOMCLASS  = YourIQGCCorePluginDerivation
        # CUSTOMHEADER = \"\\\"YourIQGCCorePluginDerivation.h\\\"\"
        include($$PWD/custom/custom.pri)
    }
}

WindowsBuild {
    # Sets up application properties
    QMAKE_TARGET_COMPANY        = "$${QUAV_ORG_NAME}"
    QMAKE_TARGET_DESCRIPTION    = "$${QUAV_APP_DESCRIPTION}"
    QMAKE_TARGET_COPYRIGHT      = "$${QUAV_APP_COPYRIGHT}"
    QMAKE_TARGET_PRODUCT        = "$${QUAV_APP_NAME}"
}

#
# Plugin configuration
#
# This allows you to build custom versions of QGC which only includes your
# specific vehicle plugin. To remove support for a firmware type completely,
# disable both the Plugin and PluginFactory entries. To include custom support
# for an existing plugin type disable PluginFactory only. Then provide you own
# implementation of FirmwarePluginFactory and use the FirmwarePlugin and
# AutoPilotPlugin classes as the base clase for your derived plugin
# implementation.

contains (CONFIG, QUAV_DISABLE_APM_PLUGIN) {
    message("Disable APM Plugin")
} else {
    CONFIG += APMFirmwarePlugin
}

contains (CONFIG, QUAV_DISABLE_APM_PLUGIN_FACTORY) {
    message("Disable APM Plugin Factory")
} else {
    CONFIG += APMFirmwarePluginFactory
}

contains (CONFIG, QUAV_DISABLE_PX4_PLUGIN) {
    message("Disable PX4 Plugin")
} else {
    CONFIG += PX4FirmwarePlugin
}

contains (CONFIG, QUAV_DISABLE_PX4_PLUGIN_FACTORY) {
    message("Disable PX4 Plugin Factory")
} else {
    CONFIG += PX4FirmwarePluginFactory
}

# Bluetooth
contains (DEFINES, QUAV_DISABLE_BLUETOOTH) {
    message("Bluetooth support disabled (manual override from command line)")
    DEFINES -= QUAV_ENABLE_BLUETOOTH
} else:exists(user_config.pri):infile(user_config.pri, DEFINES, QUAV_DISABLE_BLUETOOTH) {
    message("Bluetooth support disabled (manual override from user_config.pri)")
    DEFINES -= QUAV_ENABLE_BLUETOOTH
} else:exists(user_config.pri):infile(user_config.pri, DEFINES, QUAV_ENABLE_BLUETOOTH) {
    DEFINES += QUAV_ENABLE_BLUETOOTH
}

# QTNFC
contains (DEFINES, QUAV_DISABLE_QTNFC) {
    message("Skipping support for QTNFC (manual override from command line)")
    DEFINES -= QUAV_ENABLE_QTNFC
} else:exists(user_config.pri):infile(user_config.pri, DEFINES, QUAV_DISABLE_QTNFC) {
    message("Skipping support for QTNFC (manual override from user_config.pri)")
    DEFINES -= QUAV_ENABLE_QTNFC
} else:exists(user_config.pri):infile(user_config.pri, DEFINES, QUAV_ENABLE_QTNFC) {
    message("Including support for QTNFC (manual override from user_config.pri)")
    DEFINES += QUAV_ENABLE_QTNFC
}

# USB Camera and UVC Video Sources
contains (DEFINES, QUAV_DISABLE_UVC) {
    message("Skipping support for UVC devices (manual override from command line)")
    DEFINES += QUAV_DISABLE_UVC
} else:exists(user_config.pri):infile(user_config.pri, DEFINES, QUAV_DISABLE_UVC) {
    message("Skipping support for UVC devices (manual override from user_config.pri)")
    DEFINES += QUAV_DISABLE_UVC
}

# Qt configuration

CONFIG += qt \ thread

DebugBuild {
    CONFIG -= qtquickcompiler
} else {
    CONFIG += qtquickcompiler
}

contains(DEFINES, ENABLE_VERBOSE_OUTPUT) {
    message("Enable verbose compiler output (manual override from command line)")
} else:exists(user_config.pri):infile(user_config.pri, DEFINES, ENABLE_VERBOSE_OUTPUT) {
    message("Enable verbose compiler output (manual override from user_config.pri)")
} else {
    CONFIG += silent
}

QT += \
    concurrent \
    gui \
    location \
    network \
    opengl \
    positioning \
    qml \
    quick \
    quickcontrols2 \
    quickwidgets \
    sql \
    svg \
    widgets \
    xml \
    texttospeech \
    core-private

# Multimedia only used if QVC is enabled
!contains (DEFINES, QUAV_DISABLE_UVC) {
    QT += \
    multimedia
}


AndroidBuild || iOSBuild {
    # Android and iOS don't unclude these
} else {
    QT += \
    serialport \
}

contains(DEFINES, QUAV_ENABLE_BLUETOOTH) {
QT += \
    bluetooth \
}

contains(DEFINES, QUAV_ENABLE_QTNFC) {
QT += \
    nfc \
}

#  testlib is needed even in release flavor for QSignalSpy support
QT += testlib
ReleaseBuild {
    # We don't need the testlib console in release mode
    QT.testlib.CONFIG -= console
}

#
# Build-specific settings
#

DebugBuild {
    CONFIG += console
}

#
# Our QtLocation "plugin"
#

include(src/QtLocationPlugin/QUAVLocationPlugin.pri)

# Until pairing can be made to work cleanly on all OS it is turned off
DEFINES+=QUAV_DISABLE_PAIRING

# Pairing
contains (DEFINES, QUAV_DISABLE_PAIRING) {
    message("Skipping support for Pairing")
} else:exists(user_config.pri):infile(user_config.pri, DEFINES, QUAV_DISABLE_PAIRING) {
    message("Skipping support for Pairing (manual override from user_config.pri)")
} else {
    message("Enabling support for Pairing")
    DEFINES += QUAV_ENABLE_PAIRING
}

#
# External library configuration
#

include(QUAVExternalLibs.pri)

#
# Resources (custom code can replace them)
#

CustomBuild {
    exists($$PWD/custom/quavcontrol.qrc) {
        message("Using custom quavcontrol.qrc")
        RESOURCES += $$PWD/custom/quavcontrol.qrc
    } else {
        RESOURCES += $$PWD/quavcontrol.qrc
    }
    exists($$PWD/custom/qgcresources.qrc) {
        message("Using custom qgcresources.qrc")
        RESOURCES += $$PWD/custom/qgcresources.qrc
    } else {
        RESOURCES += $$PWD/qgcresources.qrc
    }
    exists($$PWD/custom/qgcimages.qrc) {
        message("Using custom qgcimages.qrc")
        RESOURCES += $$PWD/custom/qgcimages.qrc
    } else {
        RESOURCES += $$PWD/qgcimages.qrc
    }
    exists($$PWD/custom/InstrumentValueIcons.qrc) {
        message("Using custom InstrumentValueIcons.qrc")
        RESOURCES += $$PWD/custom/InstrumentValueIcons.qrc
    } else {
        RESOURCES += $$PWD/resources/InstrumentValueIcons/InstrumentValueIcons.qrc
    }
} else {
    DEFINES += QUAV_APPLICATION_NAME=\"\\\"QGroundControl\\\"\"
    DEFINES += QUAV_ORG_NAME=\"\\\"QGroundControl.org\\\"\"
    DEFINES += QUAV_ORG_DOMAIN=\"\\\"org.qgroundcontrol\\\"\"
    RESOURCES += \
        $$PWD/quavcontrol.qrc \
        $$PWD/qgcresources.qrc \
        $$PWD/qgcimages.qrc \
        $$PWD/resources/InstrumentValueIcons/InstrumentValueIcons.qrc \
}

#
# Main QGroundControl portion of project file
#

DebugBuild {
    # Unit Test resources
    RESOURCES +=
}

DEPENDPATH += \
    . \
    plugins

INCLUDEPATH += .

INCLUDEPATH += \
    include/ui \
    src \
    src/api \
    src/AutoPilotPlugins \
    src/FlightDisplay \
    src/FlightMap \
    src/FlightMap/Widgets \
    src/PlanView \
    src/MissionManager\
    src/PositionManager \
    src/QmlControls \
    src/QtLocationPlugin \
    src/Settings \
    src/input \
    src/lib/qmapcontrol \
    src/ui \
    src/ui/linechart \
    src/ui/map \
    src/ui/mapdisplay \
    src/ui/mission \
    src/ui/px4_configuration \
    src/ui/toolbar \
    src/ui/uas \

contains (DEFINES, QUAV_ENABLE_PAIRING) {
    INCLUDEPATH += \
}

#
# Plugin API
#

HEADERS += \
    src/AnalyzeView/MAVLinkInspectorController.h \
    src/Compression/QUAVLZMA.h \
    src/FactSystem/Fact.h \
    src/FactSystem/FactGroup.h \
    src/FactSystem/FactMetaData.h \
    src/FactSystem/FactSystem.h \
    src/FactSystem/ParameterManager.h \
    src/FactSystem/SettingsFact.h \
    src/FirmwarePlugin/FirmwarePlugin.h \
    src/FirmwarePlugin/FirmwarePluginManager.h \
    src/Joystick/JoystickManager.h \
    src/JsonHelper.h \
    src/PositionManager/PositionManager.h \
    src/PositionManager/SimulatedPosition.h \
    src/QUAV.h \
    src/QUAVCachedFileDownload.h \
    src/QUAVFileDownload.h \
    src/QUAVGeoCoordinate.h \
    src/QUAVMapPalette.h \
    src/QUAVPalette.h \
    src/QUAVTemporaryFile.h \
    src/QmlControls/QUAVControlQmlGlobal.h \
    src/QmlControls/QmlObjectListModel.h \
    src/QmlControls/ScreenToolsController.h \
    src/Settings/AppSettings.h \
    src/Settings/AutoConnectSettings.h \
    src/Settings/FlightMapSettings.h \
    src/Settings/FlyViewSettings.h \
    src/Settings/SettingsGroup.h \
    src/Settings/SettingsManager.h \
    src/Settings/UnitsSettings.h \
    src/Vehicle/CompInfo.h \
    src/Vehicle/CompInfoActuators.h \
    src/Vehicle/CompInfoEvents.h \
    src/Vehicle/CompInfoGeneral.h \
    src/Vehicle/CompInfoParam.h \
    src/Vehicle/ComponentInformationCache.h \
    src/Vehicle/ComponentInformationManager.h \
    src/Vehicle/EventHandler.h \
    src/Vehicle/FTPManager.h \
    src/Vehicle/HealthAndArmingCheckReport.h \
    src/Vehicle/InitialConnectStateMachine.h \
    src/Vehicle/MultiVehicleManager.h \
    src/Vehicle/StandardModes.h \
    src/Vehicle/StateMachine.h \
    src/Vehicle/SysStatusSensorInfo.h \
    src/Vehicle/Vehicle.h \
    src/Vehicle/VehicleDistanceSensorFactGroup.h \
    src/Vehicle/VehicleLinkManager.h \
    src/VehicleSetup/Bootloader.h \
    src/VehicleSetup/FirmwareUpgradeController.h \
    src/VehicleSetup/PX4FirmwareUpgradeThread.h \
    src/VideoManager/VideoManager.h \
    src/api/QUAVCorePlugin.h \
    src/api/QUAVOptions.h \
    src/TerrainTile.h \
    src/api/QmlComponentInfo.h \
    src/comm/LinkConfiguration.h \
    src/comm/LinkInterface.h \
    src/comm/LinkManager.h \
    src/comm/MAVLinkProtocol.h \
    src/comm/QUAVMAVLink.h \
    src/comm/QUAVSerialPortInfo.h \
    src/comm/SerialLink.h

contains (DEFINES, QUAV_ENABLE_PAIRING) {
    HEADERS += \
}

SOURCES += \
    src/AnalyzeView/MAVLinkInspectorController.cc \
    src/Compression/QUAVLZMA.cc \
    src/FactSystem/Fact.cc \
    src/FactSystem/FactGroup.cc \
    src/FactSystem/FactMetaData.cc \
    src/FactSystem/FactSystem.cc \
    src/FactSystem/ParameterManager.cc \
    src/FactSystem/SettingsFact.cc \
    src/FirmwarePlugin/FirmwarePlugin.cpp \
    src/FirmwarePlugin/FirmwarePluginManager.cc \
    src/Joystick/JoystickManager.cc \
    src/JsonHelper.cc \
    src/PositionManager/PositionManager.cc \
    src/PositionManager/SimulatedPosition.cc \
    src/QUAV.cc \
    src/QUAVCachedFileDownload.cpp \
    src/QUAVFileDownload.cc \
    src/QUAVGeoCoordinate.cc \
    src/QUAVMapPalette.cc \
    src/QUAVPalette.cc \
    src/QUAVTemporaryFile.cc \
    src/QmlControls/QUAVControlQmlGlobal.cc \
    src/QmlControls/QmlObjectListModel.cpp \
    src/Settings/AppSettings.cc \
    src/Settings/AutoConnectSettings.cc \
    src/Settings/FlightMapSettings.cc \
    src/Settings/FlyViewSettings.cc \
    src/Settings/SettingsGroup.cc \
    src/Settings/UnitsSettings.cc \
    src/Vehicle/CompInfo.cpp \
    src/Vehicle/CompInfoActuators.cc \
    src/Vehicle/CompInfoEvents.cc \
    src/Vehicle/CompInfoGeneral.cc \
    src/Vehicle/CompInfoParam.cc \
    src/Vehicle/ComponentInformationManager.cc \
    src/Vehicle/ComponnetInformationCache.cpp \
    src/Vehicle/EventHandler.cc \
    src/Vehicle/FTPManager.cc \
    src/Vehicle/HealthAndArmingCheckReport.cc \
    src/Vehicle/InitialConnectStateMachine.cc \
    src/Vehicle/MultiVehicleManager.cc \
    src/Vehicle/StandardModes.cc \
    src/Vehicle/StateMachine.cc \
    src/Vehicle/Vehicle.cc \
    src/Vehicle/VehicleDistanceSensorFactGroup.cc \
    src/Vehicle/VehicleLinkManager.cc \
    src/Vehicle/sysStatusSensorInfo.cc \
    src/VehicleSetup/Bootloader.cc \
    src/VehicleSetup/FirmwareUpgradeController.cc \
    src/VehicleSetup/PX4FirmwareUpgradeThread.cpp \
    src/VideoManager/VideoManager.cc \
    src/api/QUAVCorePlugin.cc \
    src/api/QUAVOptions.cc \
    src/TerrainTile.h \
    src/api/QmlComponentInfo.cc \
    src/comm/LinkConfiguration.cc \
    src/comm/LinkInterface.cc \
    src/comm/LinkManager.cc \
    src/comm/MavLinkProtocol.cc \
    src/comm/QUAVMAVLink.cc \
    src/comm/QUAVSerialPortInfo.cc \
    src/comm/SerialLink.cc

contains (DEFINES, QUAV_ENABLE_PAIRING) {
    SOURCES += \
}

#
# Unit Test specific configuration goes here (requires full debug build with all plugins)
#

DebugBuild { PX4FirmwarePlugin { PX4FirmwarePluginFactory { APMFirmwarePlugin { APMFirmwarePluginFactory { !MobileBuild {
    DEFINES += UNITTEST_BUILD

    INCLUDEPATH += \
        src/qgcunittest

    HEADERS += \

    SOURCES += \

} } } } } }

# Main QGC Headers and Source files

HEADERS += \
    src/QUAVApplication.h \
    src/QUAVToolbox.h \

contains (DEFINES, QUAV_ENABLE_PAIRING) {
    HEADERS += \
}

DebugBuild {
HEADERS += \
}

WindowsBuild {
    PRECOMPILED_HEADER += src/stable_headers.h
    HEADERS += src/stable_headers.h
    CONFIG -= silent
    OTHER_FILES += .appveyor.yml
}

contains(DEFINES, QUAV_ENABLE_BLUETOOTH) {
    HEADERS += \
}

contains (DEFINES, QUAV_ENABLE_PAIRING) {
    contains(DEFINES, QUAV_ENABLE_QTNFC) {
        HEADERS += \
    }
}

!contains(DEFINES, NO_SERIAL_LINK) {
HEADERS += \
}

!MobileBuild {
HEADERS += \
    src/RunGuard.h \
}

SOURCES += \
    src/QUAVApplication.cc \
    src/QUAVToolbox.cc \
    src/QmlControls/ScreenToolsController.cc \
    src/Settings/SettingsManager.cc \
    src/main.cc \

contains (DEFINES, QUAV_ENABLE_PAIRING) {
    SOURCES += \
}

DebugBuild {
SOURCES += \
}

!contains(DEFINES, NO_SERIAL_LINK) {
SOURCES += \
}

contains(DEFINES, QUAV_ENABLE_BLUETOOTH) {
    SOURCES += \
}

contains (DEFINES, QUAV_ENABLE_PAIRING) {
    contains(DEFINES, QUAV_ENABLE_QTNFC) {
        SOURCES += \
    }
}

!MobileBuild {
SOURCES += \
}

#
# Firmware Plugin Support
#

INCLUDEPATH += \
    src/AutoPilotPlugins/Common \
    src/FirmwarePlugin \

HEADERS+= \

!MobileBuild { !contains(DEFINES, NO_SERIAL_LINK) {
    HEADERS += \
}}

SOURCES += \

!MobileBuild { !contains(DEFINES, NO_SERIAL_LINK) {
    SOURCES += \
}}

# ArduPilot Specific

ArdupilotEnabled {
    HEADERS += \

    SOURCES += \
}

# ArduPilot FirmwarePlugin

APMFirmwarePlugin {
    RESOURCES *= src/FirmwarePlugin/APM/APMResources.qrc

    INCLUDEPATH += \
        src/AutoPilotPlugins/APM \

    HEADERS += \

    SOURCES += \
}

APMFirmwarePluginFactory {
}

# PX4 FirmwarePlugin

PX4FirmwarePlugin {
    RESOURCES *= src/FirmwarePlugin/PX4/PX4Resources.qrc

    INCLUDEPATH += \
        src/AutoPilotPlugins/PX4 \
        src/FirmwarePlugin/PX4 \

    HEADERS+= \

    SOURCES += \

}

PX4FirmwarePluginFactory {
}

# Fact System code

INCLUDEPATH += \

HEADERS += \

SOURCES += \

#-------------------------------------------------------------------------------------
# MAVLink Inspector

contains (DEFINES, QUAV_DISABLE_MAVLINK_INSPECTOR) {
    message("Disable mavlink inspector")
} else {
    HEADERS += \
    SOURCES += \
    QT += \
        charts
}

#-------------------------------------------------------------------------------------
# Taisync
contains (DEFINES, QUAV_GST_TAISYNC_DISABLED) {
    DEFINES -= QUAV_GST_TAISYNC_ENABLED
    message("Taisync disabled")
} else {
    contains (DEFINES, QUAV_GST_TAISYNC_ENABLED) {
        INCLUDEPATH += \

        HEADERS += \

        SOURCES += \
    }
}

#-------------------------------------------------------------------------------------
# Microhard
QUAV_GST_MICROHARD_DISABLED
contains (DEFINES, QUAV_GST_MICROHARD_DISABLED) {
    DEFINES -= QUAV_GST_MICROHARD_ENABLED
    message("Microhard disabled")
} else {
    contains (DEFINES, QUAV_GST_MICROHARD_ENABLED) {
        INCLUDEPATH += \

        HEADERS += \


        SOURCES += \
    }
}

#-------------------------------------------------------------------------------------
# Video Streaming

INCLUDEPATH += \

HEADERS += \

SOURCES += \

contains (CONFIG, DISABLE_VIDEOSTREAMING) {
    message("Skipping support for video streaming (manual override from command line)")
# Otherwise the user can still disable this feature in the user_config.pri file.
} else:exists(user_config.pri):infile(user_config.pri, DEFINES, DISABLE_VIDEOSTREAMING) {
    message("Skipping support for video streaming (manual override from user_config.pri)")
} else {

}

!VideoEnabled {
    INCLUDEPATH += \


    HEADERS += \


    SOURCES += \ 
}

#-------------------------------------------------------------------------------------
#
# Localization
#

TRANSLATIONS += $$files($$PWD/translations/QUAV_*.ts)
CONFIG+=lrelease embed_translations

#-------------------------------------------------------------------------------------
#
# Post link configuration
#

contains (CONFIG, QUAV_DISABLE_BUILD_SETUP) {
    message("Disable standard build setup")
} else {
    include(QUAVPostLinkCommon.pri)
}

#
# Installer targets
#

contains (CONFIG, QUAV_DISABLE_INSTALLER_SETUP) {
    message("Disable standard installer setup")
} else {
    include(QUAVPostLinkInstaller.pri)
}

DISTFILES += \
    src/QmlControls/QUAVControl/Specific/qmldir

include($$PWD/libs/qtandroidserialport/src/qtandroidserialport.pri)
