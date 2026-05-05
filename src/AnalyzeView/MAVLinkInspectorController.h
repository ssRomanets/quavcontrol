#pragma once

#include <QObject>
#include <QTimer>

#include "comm/MAVLinkProtocol.h"
#include "QmlControls/QmlObjectListModel.h"

class QUAVMAVLinkMessage;

/// MAVLink message field
class QUAVMAVLinkMessageField : public QObject {
    Q_OBJECT

public:
    Q_PROPERTY(QString name       READ name       CONSTANT)
    Q_PROPERTY(QString type       READ type       CONSTANT)
    Q_PROPERTY(QString value      READ value      NOTIFY valueChanged)
    Q_PROPERTY(bool    selectable READ selectable NOTIFY selectableChanged)

    QUAVMAVLinkMessageField(QUAVMAVLinkMessage* parent, QString name, QString type);

    QString name       ()       { return m_name;      }
    QString type       ()       { return m_type;      }
    QString value      ()       { return m_value;     }
    bool    selectable () const { return m_selectable;}

    void setSelectable (bool sel);
    void updateValue   (QString newValue, qreal v);

signals:
    void valueChanged();
    void selectableChanged();

private:
    QString             m_type;
    QString             m_name;
    QString             m_value;
    bool                m_selectable = true;

    QUAVMAVLinkMessage* m_msg = nullptr;
};

/// MAVLink message
class QUAVMAVLinkMessage : public QObject{
    Q_OBJECT

public:
    Q_PROPERTY(quint32             id            READ id        CONSTANT           )
    Q_PROPERTY(quint32             cid           READ cid       CONSTANT           )
    Q_PROPERTY(QString             name          READ name      CONSTANT           )
    Q_PROPERTY(qreal               messageHz     READ messageHz NOTIFY freqChanged )
    Q_PROPERTY(quint64             count         READ count     NOTIFY countChanged)
    Q_PROPERTY(QmlObjectListModel* fields        READ fields    CONSTANT           )
    Q_PROPERTY(bool                fieldSelected READ count     NOTIFY fieldSelectedChanged)
    Q_PROPERTY(bool                selected      READ selected  NOTIFY selectedChanged)

    QUAVMAVLinkMessage  (QObject* parent, mavlink_message_t* message);
    ~QUAVMAVLinkMessage ();

    quint32             id            () const { return m_message.msgid;  }
    quint32             cid           () const { return m_message.compid; }
    QString             name          ()       { return m_name; }
    qreal               messageHz     () const { return m_messageHz; }
    quint64             count         () const { return m_count; }
    quint64             lastCount     () const { return m_lastCount; }
    QmlObjectListModel* fields        ()       { return &m_fields; }
    bool                fieldSelected () const { return m_fieldSelected; }
    bool                selected      () const { return m_selected; }

    void                update        (mavlink_message_t* message);
    void                updateFreq    ();
    void                setSelected   (bool sel);

signals:
    void countChanged();
    void freqChanged ();
    void fieldSelectedChanged();
    void selectedChanged();

private:
    void m_updateFields(void);

    QmlObjectListModel m_fields;
    QString            m_name;
    qreal              m_messageHz = 0.0;
    uint64_t           m_count     = 1;
    uint64_t           m_lastCount = 0;
    mavlink_message_t  m_message;
    bool               m_fieldSelected = false;
    bool               m_selected      = false;
};

/// Vehicle MAVLink message belongs to
class QUAVMAVLinkSystem : public QObject {
    Q_OBJECT

public:
    Q_PROPERTY(quint8              id         READ id                            CONSTANT)
    Q_PROPERTY(QmlObjectListModel* messages   READ messages                      CONSTANT)
    Q_PROPERTY(QList<int>          compIDs    READ compIDs                       NOTIFY compIDsChanged)
    Q_PROPERTY(QStringList         compIDsStr READ compIDsStr                    NOTIFY compIDsChanged)
    Q_PROPERTY(int                 selected   READ selected    WRITE setSelected NOTIFY selectedChanged)

    QUAVMAVLinkSystem  (QObject* parent, quint8 id);
    ~QUAVMAVLinkSystem ();

    quint8              id         () const { return m_id;       }
    QmlObjectListModel* messages   ()       {return &m_messages; }
    QList<int>          compIDs    ()       {return m_compIDs;   }
    QStringList         compIDsStr ()       {return m_compIDsStr;}
    int                 selected   () const { return m_selected; }

    void                setSelected (int sel);
    QUAVMAVLinkMessage* findMessage (uint32_t id, uint8_t cid);
    int                 findMessage (QUAVMAVLinkMessage* message);
    void                append      (QUAVMAVLinkMessage* message);

signals:
    void compIDsChanged();
    void selectedChanged();

private:
    void m_checkCompID    (QUAVMAVLinkMessage* message);
    void m_resetSelection ();

private:
    quint8             m_id;
    QList<int>         m_compIDs;
    QStringList        m_compIDsStr;
    QmlObjectListModel m_messages;
    int                m_selected = 0;
};

/// MAVLink message inspector controller (provides the logic for UI display)
class  MAVLinkInspectorController : public QObject
{
    Q_OBJECT

public:
    MAVLinkInspectorController();
    ~MAVLinkInspectorController();

    Q_PROPERTY(QStringList         systemNames  READ systemNames  NOTIFY systemsChanged);
    Q_PROPERTY(QmlObjectListModel* systems      READ systems      NOTIFY systemsChanged);
    Q_PROPERTY(QUAVMAVLinkSystem*  activeSystem READ activeSystem NOTIFY activeSystemChanged)

    Q_INVOKABLE void setActiveSystem(int systemId);

    QmlObjectListModel* systems      () {return &m_systems;    }
    QUAVMAVLinkSystem*  activeSystem () {return m_activeSystem;}
    QStringList         systemNames  () {return m_systemNames; }

signals:
    void systemsChanged      ();
    void activeSystemChanged ();

private slots:
    void m_receiveMessage (LinkInterface* link, mavlink_message_t message);
    void m_refreshFrequency ();

private:
    QUAVMAVLinkSystem* m_findVehicle (uint8_t id);

private:
    QUAVMAVLinkSystem* m_activeSystem = nullptr;
    QTimer             m_updateFrequencyTimer;
    QStringList        m_systemNames;
    QmlObjectListModel m_systems;
};
