#include "qserialport.h"

#include "LinkConfiguration.h"
#include "LinkInterface.h"

Q_DECLARE_METATYPE(QSerialPort::SerialPortError)

/// SerialLink configuration
class SerialConfiguration: public LinkConfiguration
{
    Q_OBJECT

public:
    SerialConfiguration(const QString& name);
    SerialConfiguration(SerialConfiguration* copy);

    Q_PROPERTY(int     baud            READ baud            WRITE setBaud        NOTIFY baudChanged)
    Q_PROPERTY(int     dataBits        READ dataBits        WRITE setDataBits    NOTIFY dataBitsChanged)
    Q_PROPERTY(int     flowControl     READ flowControl     WRITE setFlowControl NOTIFY flowControlChanged)
    Q_PROPERTY(int     stopBits        READ stopBits        WRITE setStopBits    NOTIFY stopBitsChanged)
    Q_PROPERTY(int     parity          READ parity          WRITE setParity      NOTIFY parityChanged)
    Q_PROPERTY(QString portName        READ portName        WRITE setPortName    NOTIFY portNameChanged)
    Q_PROPERTY(QString portDisplayName READ portDisplayName                      NOTIFY portDisplayNameChanged)
    Q_PROPERTY(bool    usbDirect       READ usbDirect       WRITE setUsbDirect   NOTIFY usbDirectChanged)

    int     baud                  () const  { return m_baud;           }
    int     dataBits              () const  { return m_dataBits;       }
    int     flowControl           () const  { return m_flowControl;    }
    int     stopBits              () const  { return m_stopBits;       }
    int     parity                () const  { return m_parity;         }
    bool    usbDirect             () const  { return m_usbDirect;      }

    const QString portName        ()        { return m_portName;       }
    const QString portDisplayName ()        { return m_portDisplayName;}

    void setBaud       (int baud               );
    void setDataBits   (int dataBits           );
    void setFlowControl(int flowControl        );
    void setStopBits   (int stopBits           );
    void setParity     (int parity             );
    void setPortName   (const QString& portName);
    void setUsbDirect  (bool usbDirect         );

    static QString cleanPortDisplayname(const QString name);

    /// From LinkConfiguration
    LinkType type () { return LinkConfiguration::TypeSerial;}

signals:
    void baudChanged            ();
    void dataBitsChanged        ();
    void flowControlChanged     ();
    void stopBitsChanged        ();
    void parityChanged          ();
    void portNameChanged        ();
    void portDisplayNameChanged ();
    void usbDirectChanged       (bool usbDirect);

private:
    int     m_baud;
    int     m_dataBits;
    int     m_flowControl;
    int     m_stopBits;
    int     m_parity;
    QString m_portName;
    QString m_portDisplayName;
    bool    m_usbDirect;
};

class SerialLink : public LinkInterface
{
    Q_OBJECT

public:
    SerialLink(SharedLinkConfigurationPtr& config, bool isPX4Flow = false);
    virtual ~SerialLink();

    // LinkInterface overrides
    bool isConnected(void) const override;
    void disconnect (void) override;

private slots:
    void m_writeBytes(const QByteArray data) override;

public slots:
    void linkError(QSerialPort::SerialPortError error);

private slots:
    void m_readBytes (void);

private:
    // LinkInterface overrides
    bool m_connect(void) override;

    void m_emitLinkError   (const QString& errorMsg);
    bool m_hardwareConnect (QSerialPort::SerialPortError& error, QString& errorString);
    bool m_isBootloader    (void);

    QSerialPort*         m_port         = nullptr;
    SerialConfiguration* m_serialConfig = nullptr;
};

