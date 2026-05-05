#pragma once

#include <memory>

class LinkInterface;

/// Interface holding link specific settings.
class LinkConfiguration : public QObject
{
    Q_OBJECT

public:
    LinkConfiguration(const QString& name);
    LinkConfiguration(LinkConfiguration* copy);
    virtual ~LinkConfiguration() {}

    Q_PROPERTY(QString        name        READ name          WRITE setName        NOTIFY nameChanged)
    Q_PROPERTY(LinkInterface* link        READ link                               NOTIFY linkChanged)
    Q_PROPERTY(bool           dynamic     READ isDynamic     WRITE setDynamic     NOTIFY dynamicChanged)
    Q_PROPERTY(bool           autoConnect READ isAutoConnect WRITE setAutoConnect NOTIFY autoConnectChanged)
    Q_PROPERTY(bool           highLatency READ isHighLatency WRITE setHighLatency NOTIFY highLatencyChanged)

    // Property accessors
    QString        name(void) const {return m_name;}
    LinkInterface* link(void) {return m_link.lock().get();}

    void           setName(const QString name);

    ///  The link types supported by QGC
    ///  Any changes here MUST be reflected in LinkManager::linkTypeStrings()
    enum LinkType {
        TypeSerial,
        TypeUdp,
        TypeTcp,
        TypeLogReplay,
        TypeLast
    };
    Q_ENUM(LinkType);

    bool isDynamic     () const { return m_dynamic;}
    bool isAutoConnect () const { return m_autoConnect;}

    /*!
     *
     * Is this a High Latency configuration?
     * @return True if this is an High Latency configuration (link with large delays).
     */
    bool isHighLatency() const {return m_highLatency; }

    /*!
     * Set if this is this a dynamic configuration. (decided at runtime)
    */
    void setDynamic(bool dynamic = true) {m_dynamic = dynamic; emit dynamicChanged(); }

    /*!
     * Set if this is this an Auto Connect configuration.
    */
    void setAutoConnect(bool autoc = true) {m_autoConnect = autoc; emit autoConnectChanged();}

    /*!
     * Set if this is this an High Latency configuration.
    */
    void setHighLatency(bool hl = false) {m_highLatency = hl; emit highLatencyChanged(); }

    /*!
     * @brief Connection type
     *
     * Pure virtual method returning one of the -TypeXxx types above.
     * @return The type of links these settings belong to.
     */
    virtual LinkType type() = 0;

signals:
    void nameChanged        (const QString& name);
    void dynamicChanged     ();
    void autoConnectChanged ();
    void highLatencyChanged ();
    void linkChanged        ();

protected:
    std::weak_ptr<LinkInterface> m_link;

private:
    QString m_name;
    bool m_dynamic;
    bool m_autoConnect;
    bool m_highLatency;
};

typedef std::shared_ptr<LinkConfiguration> SharedLinkConfigurationPtr;
