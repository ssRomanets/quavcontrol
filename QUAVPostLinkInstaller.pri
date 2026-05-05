################################################################################
#
# (c) 2009-2020 QGROUNDCONTROL PROJECT <http://www.qgroundcontrol.org>
#
# QGroundControl is licensed according to the terms in the file
# COPYING.md in the root of the source code directory.
#
################################################################################

# These are the Post Link steps which are specific to installer builds

installer {
    DEFINES += QUAV_INSTALL_RELEASE
    WindowsBuild {
        QMAKE_POST_LINK += $$escape_expand(\\n) $$quote("\"C:\\Program Files \(x86\)\\NSIS\\makensis.exe\"" $$(QUAV_NSIS_INSTALLER_PARAMETERS) /DDRIVER_MSI="\"$${QUAV_INSTALLER_DRIVER_MSI}\"" /DINSTALLER_ICON="\"$${QUAV_INSTALLER_ICON}\"" /DHEADER_BITMAP="\"$${QUAV_INSTALLER_HEADER_BITMAP}\"" /DAPPNAME="\"$${QUAV_APP_NAME}\"" /DEXENAME="\"$${TARGET}\"" /DORGNAME="\"$${QUAV_ORG_NAME}\"" /DDESTDIR=$${DESTDIR} /NOCD "\"/XOutFile $${DESTDIR}\\$${TARGET}-installer.exe\"" "\"$${QUAV_INSTALLER_SCRIPT}\"")
        OTHER_FILES += $${QUAV_INSTALLER_SCRIPT}
    }
}
