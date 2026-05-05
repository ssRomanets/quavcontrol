#include "FTPManager.h"
#include "Vehicle.h"

const char* FTPManager::mavlinkFTPScheme = "mftp";

FTPManager::FTPManager(Vehicle* vehicle)
           : QObject(vehicle)
           , m_vehicle(vehicle)
{

}

bool FTPManager::download(
    uint8_t fromCompId, const QString& fromURI, const QString& toDir, const QString fileName, bool checksize
)
{
    return true;
}
