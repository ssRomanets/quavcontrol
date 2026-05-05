#include "FirmwarePlugin.h"
#include "Vehicle/Vehicle.h"

static FirmwarePluginFactoryRegister* m_instance = nullptr;

FirmwarePluginFactory::FirmwarePluginFactory(void)
{
    FirmwarePluginFactoryRegister::instance()->registerPluginFactory(this);
}

FirmwarePluginFactoryRegister* FirmwarePluginFactoryRegister::instance(void)
{
    if (!m_instance) {m_instance = new FirmwarePluginFactoryRegister;}
    return m_instance;
}

FirmwarePlugin::FirmwarePlugin(void){}

QString FirmwarePlugin::flightMode(uint8_t base_mode, uint32_t custom_mode) const
{
    QString flightMode;

    struct Bit2Name {
        uint8_t baseModeBit;
        const char* name;
    };

    static const struct Bit2Name rgBit2Name[] = {
        {MAV_MODE_FLAG_MANUAL_INPUT_ENABLED, "Manual"},
        {MAV_MODE_FLAG_STABILIZE_ENABLED, "Stabilize"},
        {MAV_MODE_FLAG_GUIDED_ENABLED, "Guided"},
        {MAV_MODE_FLAG_AUTO_ENABLED, "Auto"},
        {MAV_MODE_FLAG_TEST_ENABLED, "Test"}
    };

    Q_UNUSED(custom_mode);

    if (base_mode == 0) {
        flightMode = "PreFlight";
    } else if (base_mode & MAV_MODE_FLAG_CUSTOM_MODE_ENABLED) {
        flightMode = QString("Custom:0x%1").arg(custom_mode, 0, 16);
    } else {
        for (size_t i=0; i < sizeof(rgBit2Name)/sizeof(rgBit2Name[0]); i++) {
            if (base_mode & rgBit2Name[i].baseModeBit) {
                if (i != 0) { flightMode += " ";}
                flightMode += rgBit2Name[i].name;
            }
        }
    }

    return flightMode;
}

QString FirmwarePlugin::vehicleImageCompass(const Vehicle* vehicle) const
{
    return QStringLiteral("/qmlimages/vehicleArrowOutline.svg");
}

const FirmwarePlugin::remapParamNameMajorVersionMap_t& FirmwarePlugin::paramNameRemapMajorVersionMap(void) const
{
    static const remapParamNameMajorVersionMap_t remap;
    return remap;
}

int FirmwarePlugin::remapParamNameHigestMinorVersionNumber(int) const
{
    return 0;
}

void FirmwarePlugin::checkIfIsLatestStable(Vehicle* vehicle)
{

}
