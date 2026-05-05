#include "qserialport.h"

#include "QUAV.h"
#include "QUAVApplication.h"
#include "SerialLink.h"
#include "QUAVSerialPortInfo.h"
#include "LinkConfiguration.h"

SerialLink::SerialLink(SharedLinkConfigurationPtr& config, bool isPX4Flow)
          : LinkInterface(config, isPX4Flow)
          , m_serialConfig(qobject_cast<SerialConfiguration*>(config.get()))
{
//    qDebug()<<"Create SerialLink portName:baud:flowControl:parity:dataButs:stopBits"
//            <<m_serialConfig->portName()<<m_serialConfig->baud()<<m_serialConfig->flowControl()
//            <<m_serialConfig->parity()<<m_serialConfig->dataBits()<<m_serialConfig->stopBits();
}

SerialLink::~SerialLink(){
//    qDebug()<<"SerialLink::~SerialLink() disconnect()";
    disconnect();
}

bool SerialLink::m_isBootloader()
{
    QList<QSerialPortInfo> portList = QSerialPortInfo::availablePorts();
    if (portList.count() == 0)
    {
        return false;
    }

    for (const QSerialPortInfo& info: portList)
    {
        qDebug()<<"PortName : "<<info.portName()<<"Description : "<<info.description();
        qDebug()<<"Manufacturer: "<<info.manufacturer();

        if (
            info.portName().trimmed() == m_serialConfig->portName() &&
            (info.description().toLower().contains("bootloader") ||
             info.description().toLower().contains("px4 bl")     ||
             info.description().toLower().contains("px4 fmu v1.6"))
        ) {
            qDebug()<<"BOOTLOADER FOUND";
            return true;
        }
    }
    return false;
}

void SerialLink::m_writeBytes(const QByteArray data)
{
    if (m_port && m_port->isOpen()) {
        bytesSent(this, data);
        m_port->write(data);
    } else {
        // Error occurred
        qWarning()<<"Serial port not writeable";
        m_emitLinkError(tr("Could not send data - link %1 is disconnected!").arg(m_config->name()));
    }
}

void SerialLink::disconnect(void)
{
    if (m_port) {
        // This prevents stale signals from calling the link after it has been deleted
        QObject::disconnect(m_port, &QIODevice::readyRead, this, &SerialLink::m_readBytes);
        m_port->close();
        m_port->deleteLater();
        m_port = nullptr;
        qDebug()<<"emit disconnected();";
        emit disconnected();
    }
}

bool SerialLink::m_connect(void)
{
    qDebug()<<"CONNECT CALLED";

    if (m_port) {
        qWarning()<<"connect called while already connected";
        return true;
    }

    QSerialPort::SerialPortError error;
    QString                      errorString;

    // Initialize the connection
    if (!m_hardwareConnect(error, errorString)) {
        if (m_config->isAutoConnect()) {
            // Be careful with spitting out open error related to trying to open a busy port using autoconnect
            if (error == QSerialPort::PermissionError) {
                // Device already open, ignore and fail connect
                return false;
            }
        }

        m_emitLinkError(tr("Error connecting: Could not create port. %1").arg(errorString));
        return false;
    }

    return true;
}

/// Performs the actual hardware port connection.
///     @param[out] error if failed
///     @param[out] error string if failed
/// @return success/fail
bool SerialLink::m_hardwareConnect(QSerialPort::SerialPortError& error, QString& errorString)
{
    qDebug()<<"SerialLink";
    if (m_port) {
        qDebug()<<"SerialLink:"<<QString::number((qulonglong)this, 16)<<"closing port";
        m_port->close();

        // Wait 50 ms while continuing to run the event queue
        for (unsigned i = 0; i < 10; i++) {
            QUAV::SLEEP::usleep(5000);
            quavApp()->processEvents(QEventLoop::ExcludeUserInputEvents);
        }
        delete m_port;
        m_port = nullptr;
    }

    qDebug()<<"SerialLink: hardwareConnect to "<<m_serialConfig->portName();

    // If we are in the Pixhawk bootloader code wait for it to timeout
    if (m_isBootloader()) {
        qDebug()<<"Not connecting to a bootloader, waiting for 2nd chance";
        const unsigned retry_limit = 12;
        unsigned retries;

        for (retries = 0; retries < retry_limit; retries++) {
            if (!m_isBootloader()) {
                // Wait 500 ms while continuing to run the event loop
                for (unsigned i = 0; i < 100; i++) {
                    QUAV::SLEEP::msleep(5);
                    quavApp()->processEvents(QEventLoop::ExcludeUserInputEvents);
                }
                break;
            }

            // Wait 500 ms while continuing to run the event loop
            for (unsigned i = 0; i < 100; i++) {
                QUAV::SLEEP::msleep(5);
                quavApp()->processEvents(QEventLoop::ExcludeUserInputEvents);
            }
        }

        // Check limit
        if (retries == retry_limit) {
            // bail out
            qWarning() << "Timeout waiting for something other than booloader";
            return false;
        }
    }

    qDebug()<<"m_serialConfig->portName()"<<m_serialConfig->portName();

    m_port = new QSerialPort(m_serialConfig->portName(), this);

    QObject::connect(m_port, &QSerialPort::errorOccurred, this, &SerialLink::linkError);
    QObject::connect(m_port, &QIODevice::readyRead,       this, &SerialLink::m_readBytes);

    // Try to open the port three times
    for (int openRetries = 0; openRetries < 3; openRetries++) {
        if (!m_port->open(QIODevice::ReadWrite)) {
            qDebug()<<"Port open failed, retrying";

            // Wait 250 ms while continuing to run the event loop
            for (unsigned i = 0; i < 50; i++) {
                QUAV::SLEEP::msleep(5);
                quavApp()->processEvents(QEventLoop::ExcludeUserInputEvents);
            }
            quavApp()->processEvents(QEventLoop::ExcludeUserInputEvents);
        } else {
            break;
        }
    }

    if (!m_port->isOpen()) {
        error = m_port->error();
        errorString = m_port->errorString();
        m_port->close();
        delete m_port;
        m_port = nullptr;
        return false;
    }

    m_port->setDataTerminalReady(true);

    qDebug()<<"Configuring port";
    m_port->setBaudRate    (m_serialConfig->baud());
    m_port->setDataBits    (static_cast<QSerialPort::DataBits>    (m_serialConfig->dataBits()));
    m_port->setFlowControl (static_cast<QSerialPort::FlowControl> (m_serialConfig->flowControl()));
    m_port->setStopBits    (static_cast<QSerialPort::StopBits>    (m_serialConfig->stopBits()));
    m_port->setParity      (static_cast<QSerialPort::Parity>      (m_serialConfig->parity()));

    qDebug()<<"Connection SerialLink: "<<"with settings"
            <<m_serialConfig->portName()
            <<m_serialConfig->baud()
            <<m_serialConfig->dataBits()
            <<m_serialConfig->parity()
            <<m_serialConfig->stopBits();

    return true;
}

void SerialLink::m_readBytes(void)
{
    if (m_port && m_port->isOpen()) {
        qint64 byteCount = m_port->bytesAvailable();
        if (byteCount) {
            QByteArray buffer;
            buffer.resize(byteCount);
            m_port->read(buffer.data(), buffer.size());
            emit bytesReceived(this, buffer);
        }
    } else {
        //Error occured
        qWarning()<<"Serial port not readable";
        m_emitLinkError(tr("Could not read data - link %1 is disconnected!").arg(m_config->name()));
    }
}

void SerialLink::linkError(QSerialPort::SerialPortError error)
{
    switch (error) {
        case QSerialPort::NoError: break;
        case QSerialPort::ResourceError:
        {
            m_connectionRemoved();
            break;
        }
        default: break;
    }
}

bool SerialLink::isConnected() const
{
    bool isConnected = false;
    if (m_port) {isConnected = m_port->isOpen();}
    return isConnected;
}

void SerialLink::m_emitLinkError(const QString& errorMsg)
{
    QString msg("Error on link %1. %2");
    qDebug() << errorMsg;
    emit communicationError(tr("Link Error"), msg.arg(m_config->name()).arg(errorMsg));
}

SerialConfiguration::SerialConfiguration(const QString& name): LinkConfiguration(name)
{
    m_baud        = 57600;
    m_flowControl = QSerialPort::NoFlowControl;
    m_parity      = QSerialPort::NoParity;
    m_dataBits    = 8;
    m_stopBits    = 1;
    m_usbDirect   = false;
}

SerialConfiguration::SerialConfiguration(SerialConfiguration* copy) : LinkConfiguration(copy)
{
    m_baud            = copy->baud();
    m_flowControl     = copy->flowControl();
    m_parity          = copy->parity();
    m_dataBits        = copy->dataBits();
    m_stopBits        = copy->stopBits();
    m_portName        = copy->portName();
    m_portDisplayName = copy->portDisplayName();
    m_usbDirect       = copy->m_usbDirect;
}

void SerialConfiguration::setBaud       (int baud        ) {m_baud        = baud;}
void SerialConfiguration::setDataBits   (int dataBits    ) {m_dataBits    = dataBits;}
void SerialConfiguration::setFlowControl(int flowControl ) {m_flowControl = flowControl;}
void SerialConfiguration::setStopBits   (int stopBits    ) {m_stopBits    = stopBits;}
void SerialConfiguration::setParity     (int parity      ) {m_parity      = parity;}

void SerialConfiguration::setPortName   (const QString& portName)
{
    // No effect on a running connection
    QString pname = portName.trimmed();
    if (!pname.isEmpty() && pname != m_portName) {
        m_portName = pname;
        m_portDisplayName = cleanPortDisplayname(pname);
    }
}

QString SerialConfiguration::cleanPortDisplayname(const QString name)
{
    QString pname = name.trimmed();
    pname.replace("\\\\.\\", "");
    return pname;
}

void SerialConfiguration::setUsbDirect  (bool usbDirect)
{
    if (m_usbDirect != usbDirect) {
        m_usbDirect = usbDirect;
        emit usbDirectChanged(m_usbDirect);
    }
}
