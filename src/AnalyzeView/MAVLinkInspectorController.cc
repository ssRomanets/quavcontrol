#include "MAVLinkInspectorController.h"
#include "QUAVApplication.h"


QUAVMAVLinkMessageField::QUAVMAVLinkMessageField(QUAVMAVLinkMessage * parent, QString name, QString type)
                       : QObject(parent)
                       , m_type(type)
                       , m_name (name)
                       , m_msg(parent)
{
//    qDebug()<<"Field:"<<name<<type;
}

void QUAVMAVLinkMessageField::setSelectable(bool sel)
{
    if (m_selectable != sel) {
        m_selectable = sel;
        emit selectableChanged();
    }
}

void QUAVMAVLinkMessageField::updateValue(QString newValue, qreal v)
{
    if (m_value != newValue) {
        m_value = newValue;
        emit valueChanged();
    }
}

//-----------------------------------------------------------------------------
QUAVMAVLinkMessage::QUAVMAVLinkMessage(QObject* parent, mavlink_message_t* message)
                  : QObject(parent)
{
    m_message = *message;
    const mavlink_message_info_t* msgInfo = mavlink_get_message_info(message);

    if (!msgInfo) {
        qWarning()<< QStringLiteral("QGCMAVLinkMessage NULL msgInfo msgid(%1)").arg(message->msgid);
        return;
    }

    m_name = QString(msgInfo->name);
    for (unsigned int i = 0; i < msgInfo->num_fields; ++i)
    {
        QString type = QString("?");
        switch (msgInfo->fields[i].type) {
            case MAVLINK_TYPE_CHAR:     type = QString("char");     break;
            case MAVLINK_TYPE_UINT8_T:  type = QString("uint8_t");  break;
            case MAVLINK_TYPE_INT8_T:   type = QString("int8_t");   break;
            case MAVLINK_TYPE_UINT16_T: type = QString("uint16_t"); break;
            case MAVLINK_TYPE_INT16_T:  type = QString("int16_t");  break;
            case MAVLINK_TYPE_UINT32_T: type = QString("uint32_t"); break;
            case MAVLINK_TYPE_INT32_T:  type = QString("int32_t");  break;
            case MAVLINK_TYPE_FLOAT:    type = QString("float");    break;
            case MAVLINK_TYPE_DOUBLE:   type = QString("double");   break;
            case MAVLINK_TYPE_UINT64_T: type = QString("uint64_t"); break;
            case MAVLINK_TYPE_INT64_T:  type = QString("int64_t");  break;
        }
        QUAVMAVLinkMessageField* f = new QUAVMAVLinkMessageField(this, msgInfo->fields[i].name, type);
        m_fields.append(f);
    }
}

QUAVMAVLinkMessage::~QUAVMAVLinkMessage()
{
    m_fields.clearAndDeleteContents();
}

void QUAVMAVLinkMessage::updateFreq()
{
    quint64 msgCount = m_count - m_lastCount;
    m_messageHz = (0.2*m_messageHz) + (0.8*msgCount);
    m_lastCount = m_count;
    emit freqChanged();
}

void QUAVMAVLinkMessage::setSelected(bool sel)
{
    if (m_selected != sel) {
        m_selected = sel;
        m_updateFields();
        emit selectedChanged();
    }
}

void QUAVMAVLinkMessage::update(mavlink_message_t* message)
{
    m_count++;
    m_message = *message;

    if (m_selected) {
         // Don't update field info unless selected to reduce perf hit of message processing
        m_updateFields();
    }
    emit countChanged();
}

void QUAVMAVLinkMessage::m_updateFields(void)
{
    const mavlink_message_info_t* msgInfo = mavlink_get_message_info(&m_message);
    if (!msgInfo) {
        qWarning() << QStringLiteral("QGCMAVLinkMessage::update NULL msgInfo msgid(%1)").arg(m_message.msgid);
        return;
    }
    if(m_fields.count() != static_cast<int>(msgInfo->num_fields)) {
        qWarning() << QStringLiteral("QGCMAVLinkMessage::update msgInfo field count mismatch msgid(%1)").arg(m_message.msgid);
        return;
    }

    uint8_t* m = reinterpret_cast<uint8_t*>(&m_message.payload64[0]);
    for (unsigned int i = 0; i < msgInfo->num_fields; ++i) {
        QUAVMAVLinkMessageField* f = qobject_cast<QUAVMAVLinkMessageField*>(m_fields.get(static_cast<int>(i)));
        if(f) {
            const unsigned int offset = msgInfo->fields[i].wire_offset;
            const unsigned int array_length = msgInfo->fields[i].array_length;
            static const unsigned int array_buffer_length = (MAVLINK_MAX_PAYLOAD_LEN + MAVLINK_NUM_CHECKSUM_BYTES + 7);
            switch (msgInfo->fields[i].type) {
            case MAVLINK_TYPE_CHAR:
                f->setSelectable(false);
                if (array_length > 0) {
                    char* str = reinterpret_cast<char*>(m + offset);
                    // Enforce null termination
                    str[array_length - 1] = '\0';
                    QString v(str);
                    f->updateValue(v, 0);
                } else {
                    // Single char
                    char b = *(reinterpret_cast<char*>(m + offset));
                    QString v(b);
                    f->updateValue(v, 0);
                }
                break;
            case MAVLINK_TYPE_UINT8_T:
                if (array_length > 0) {
                    uint8_t* nums = m + offset;
                    QString tmp("%1, ");
                    QString string;
                    for (unsigned int j = 0; j < array_length - 1; ++j) {
                        string += tmp.arg(nums[j]);
                    }
                    string += QString::number(nums[array_length - 1]);
                    f->updateValue(string, static_cast<qreal>(nums[0]));
                } else {
                    // Single value
                    uint8_t u = *(m + offset);
                    f->updateValue(QString::number(u), static_cast<qreal>(u));
                }
                break;
            case MAVLINK_TYPE_INT8_T:
                if (array_length > 0) {
                    int8_t* nums = reinterpret_cast<int8_t*>(m + offset);
                    QString tmp("%1, ");
                    QString string;
                    for (unsigned int j = 0; j < array_length - 1; ++j) {
                        string += tmp.arg(nums[j]);
                    }
                    string += QString::number(nums[array_length - 1]);
                    f->updateValue(string, static_cast<qreal>(nums[0]));
                } else {
                    // Single value
                    int8_t n = *(reinterpret_cast<int8_t*>(m + offset));
                    f->updateValue(QString::number(n), static_cast<qreal>(n));
                }
                break;
            case MAVLINK_TYPE_UINT16_T:
                if (array_length > 0) {
                    uint16_t nums[array_buffer_length / sizeof(uint16_t)];
                    memcpy(nums, m + offset,  sizeof(uint16_t) * array_length);
                    QString tmp("%1, ");
                    QString string;
                    for (unsigned int j = 0; j < array_length - 1; ++j) {
                        string += tmp.arg(nums[j]);
                    }
                    string += QString::number(nums[array_length - 1]);
                    f->updateValue(string, static_cast<qreal>(nums[0]));
                } else {
                    // Single value
                    uint16_t n;
                    memcpy(&n, m + offset, sizeof(uint16_t));
                    f->updateValue(QString::number(n), static_cast<qreal>(n));
                }
                break;
            case MAVLINK_TYPE_INT16_T:
                if (array_length > 0) {
                    int16_t nums[array_buffer_length / sizeof(int16_t)];
                    memcpy(nums, m + offset,  sizeof(int16_t) * array_length);
                    QString tmp("%1, ");
                    QString string;
                    for (unsigned int j = 0; j < array_length - 1; ++j) {
                        string += tmp.arg(nums[j]);
                    }
                    string += QString::number(nums[array_length - 1]);
                    f->updateValue(string, static_cast<qreal>(nums[0]));
                } else {
                    // Single value
                    int16_t n;
                    memcpy(&n, m + offset, sizeof(int16_t));
                    f->updateValue(QString::number(n), static_cast<qreal>(n));
                }
                break;
            case MAVLINK_TYPE_UINT32_T:
                if (array_length > 0) {
                    uint32_t nums[array_buffer_length / sizeof(uint32_t)];
                    memcpy(nums, m + offset,  sizeof(uint32_t) * array_length);
                    QString tmp("%1, ");
                    QString string;
                    for (unsigned int j = 0; j < array_length - 1; ++j) {
                        string += tmp.arg(nums[j]);
                    }
                    string += QString::number(nums[array_length - 1]);
                    f->updateValue(string, static_cast<qreal>(nums[0]));
                } else {
                    // Single value
                    uint32_t n;
                    memcpy(&n, m + offset, sizeof(uint32_t));
                    //-- Special case
                    if(m_message.msgid == MAVLINK_MSG_ID_SYSTEM_TIME) {
                        QDateTime d = QDateTime::fromMSecsSinceEpoch(static_cast<qint64>(n),Qt::UTC,0);
                        f->updateValue(d.toString("HH:mm:ss"), static_cast<qreal>(n));
                    } else {
                        f->updateValue(QString::number(n), static_cast<qreal>(n));
                    }
                }
                break;
            case MAVLINK_TYPE_INT32_T:
                if (array_length > 0) {
                    int32_t nums[array_buffer_length / sizeof(int32_t)];
                    memcpy(nums, m + offset,  sizeof(int32_t) * array_length);
                    QString tmp("%1, ");
                    QString string;
                    for (unsigned int j = 0; j < array_length - 1; ++j) {
                        string += tmp.arg(nums[j]);
                    }
                    string += QString::number(nums[array_length - 1]);
                    f->updateValue(string, static_cast<qreal>(nums[0]));
                } else {
                    // Single value
                    int32_t n;
                    memcpy(&n, m + offset, sizeof(int32_t));
                    f->updateValue(QString::number(n), static_cast<qreal>(n));
                }
                break;
            case MAVLINK_TYPE_FLOAT:
                if (array_length > 0) {
                    float nums[array_buffer_length / sizeof(float)];
                    memcpy(nums, m + offset,  sizeof(float) * array_length);
                    QString tmp("%1, ");
                    QString string;
                    for (unsigned int j = 0; j < array_length - 1; ++j) {
                       string += tmp.arg(static_cast<double>(nums[j]));
                    }
                    string += QString::number(static_cast<double>(nums[array_length - 1]));
                    f->updateValue(string, static_cast<qreal>(nums[0]));
                } else {
                    // Single value
                    float fv;
                    memcpy(&fv, m + offset, sizeof(float));
                    f->updateValue(QString::number(static_cast<double>(fv)), static_cast<qreal>(fv));
                }
                break;
            case MAVLINK_TYPE_DOUBLE:
                if (array_length > 0) {
                    double nums[array_buffer_length / sizeof(double)];
                    memcpy(nums, m + offset,  sizeof(double) * array_length);
                    QString tmp("%1, ");
                    QString string;
                    for (unsigned int j = 0; j < array_length - 1; ++j) {
                        string += tmp.arg(nums[j]);
                    }
                    string += QString::number(static_cast<double>(nums[array_length - 1]));
                    f->updateValue(string, static_cast<qreal>(nums[0]));
                } else {
                    // Single value
                    double d;
                    memcpy(&d, m + offset, sizeof(double));
                    f->updateValue(QString::number(d), static_cast<qreal>(d));
                }
                break;
            case MAVLINK_TYPE_UINT64_T:
                if (array_length > 0) {
                    uint64_t nums[array_buffer_length / sizeof(uint64_t)];
                    memcpy(nums, m + offset,  sizeof(uint64_t) * array_length);
                    QString tmp("%1, ");
                    QString string;
                    for (unsigned int j = 0; j < array_length - 1; ++j) {
                        string += tmp.arg(nums[j]);
                    }
                    string += QString::number(nums[array_length - 1]);
                    f->updateValue(string, static_cast<qreal>(nums[0]));
                } else {
                    // Single value
                    uint64_t n;
                    memcpy(&n, m + offset, sizeof(uint64_t));
                    //-- Special case
                    if(m_message.msgid == MAVLINK_MSG_ID_SYSTEM_TIME) {
                        QDateTime d = QDateTime::fromMSecsSinceEpoch(n/1000,Qt::UTC,0);
                        f->updateValue(d.toString("yyyy MM dd HH:mm:ss"), static_cast<qreal>(n));
                    } else {
                        f->updateValue(QString::number(n), static_cast<qreal>(n));
                    }
                }
                break;
            case MAVLINK_TYPE_INT64_T:
                if (array_length > 0) {
                    int64_t nums[array_buffer_length / sizeof(int64_t)];
                    memcpy(nums, m + offset,  sizeof(int64_t) * array_length);
                    QString tmp("%1, ");
                    QString string;
                    for (unsigned int j = 0; j < array_length - 1; ++j) {
                        string += tmp.arg(nums[j]);
                    }
                    string += QString::number(nums[array_length - 1]);
                    f->updateValue(string, static_cast<qreal>(nums[0]));
                } else {
                    // Single value
                    int64_t n;
                    memcpy(&n, m + offset, sizeof(int64_t));
                    f->updateValue(QString::number(n), static_cast<qreal>(n));
                }
                break;
            }
        }
    }
}

//-----------------------------------------------------------------------------
QUAVMAVLinkSystem::QUAVMAVLinkSystem(QObject* parent, quint8 id)
                 : QObject(parent)
                 , m_id(id)
{
//    qDebug()<<"New Vehicle:"<<id;
}

QUAVMAVLinkSystem::~QUAVMAVLinkSystem(){}

QUAVMAVLinkMessage* QUAVMAVLinkSystem::findMessage(uint32_t id, uint8_t cid)
{
    for (int i = 0; i < m_messages.count(); i++) {
        QUAVMAVLinkMessage* m = qobject_cast<QUAVMAVLinkMessage*>(m_messages.get(i));
        if (m) { if (m->id() == id && m->cid() == cid) { return m;}}
    }
    return nullptr;
}

int QUAVMAVLinkSystem::findMessage(QUAVMAVLinkMessage* message)
{
    for (int i = 0; i < m_messages.count(); i++) {
        QUAVMAVLinkMessage* m = qobject_cast<QUAVMAVLinkMessage*>(m_messages.get(i));
        if (m && m == message) {return i;}
    }
    return -1;
}

void QUAVMAVLinkSystem::m_resetSelection()
{
    for (int i = 0; i < m_messages.count(); i++) {
        QUAVMAVLinkMessage* m = qobject_cast<QUAVMAVLinkMessage*>(m_messages.get(i));
        if (m && m->selected()) {
            m->setSelected(false);
            emit m->selectedChanged();
        }
    }
}

void QUAVMAVLinkSystem::setSelected(int sel)
{
    if (sel < m_messages.count()) {
        m_selected = sel;
        emit selectedChanged();
        m_resetSelection();
        QUAVMAVLinkMessage* m = qobject_cast<QUAVMAVLinkMessage*>(m_messages.get(sel));
        if (m && !m->selected()) {
            m->setSelected(true);
            emit m->selectedChanged();
        }
    }
}

static bool messages_sort(QObject* a, QObject* b)
{
    QUAVMAVLinkMessage* aa = qobject_cast<QUAVMAVLinkMessage*>(a);
    QUAVMAVLinkMessage* bb = qobject_cast<QUAVMAVLinkMessage*>(b);
    if (!aa || !bb) return false;
    if (aa->name() == bb->name()) return aa->name() < bb->name();
    return aa->name() < bb->name();
}

void QUAVMAVLinkSystem::append(QUAVMAVLinkMessage* message)
{
    //-- Save selected message
    QUAVMAVLinkMessage* selectedMsg = nullptr;
    if (m_messages.count()) {
        selectedMsg = qobject_cast<QUAVMAVLinkMessage*>(m_messages.get(m_selected));
    } else {
        message->setSelected(true);
    }
    m_messages.append(message);

    //-- Sort messages by id and then cid
    if (m_messages.count() > 0) {
        m_messages.beginReset();
        std::sort(m_messages.objectList()->begin(), m_messages.objectList()->end(), messages_sort);
        m_messages.endReset();
        m_checkCompID(message);
    }

    //-- Remember selected message
    if (selectedMsg) {
        int idx = findMessage(selectedMsg);
        if (idx >= 0) {
            m_selected = idx;
            emit selectedChanged();
        }
    }
}

void QUAVMAVLinkSystem::m_checkCompID(QUAVMAVLinkMessage* message)
{
    if (m_compIDsStr.isEmpty()) {
        m_compIDsStr <<tr("Comp All");
    }

    if (!m_compIDs.contains(static_cast<int>(message->cid()))) {
        int cid = static_cast<int>(message->cid());
        m_compIDs.append(cid);
        m_compIDsStr<<tr("Comp %1").arg(cid);
        emit compIDsChanged();
    }
}

//-----------------------------------------------------------------------------

QUAVMAVLinkSystem* MAVLinkInspectorController::m_findVehicle(uint8_t id)
{
    for (int i = 0; i < m_systems.count(); i++)
    {
        QUAVMAVLinkSystem* v = qobject_cast<QUAVMAVLinkSystem*>(m_systems.get(i));
        if (v) { if (v->id() == id) { return v; }}
    }
    return nullptr;
}

MAVLinkInspectorController::MAVLinkInspectorController()
{
    MAVLinkProtocol* mavlinkProtocol = quavApp()->toolbox()->mavlinkProtocol();
    connect(mavlinkProtocol, &MAVLinkProtocol::messageReceived, this, &MAVLinkInspectorController::m_receiveMessage);
    connect(&m_updateFrequencyTimer, &QTimer::timeout, this, &MAVLinkInspectorController::m_refreshFrequency);
    m_updateFrequencyTimer.start(1000);
}

MAVLinkInspectorController::~MAVLinkInspectorController(){
    m_systems.clearAndDeleteContents();
}

void MAVLinkInspectorController::m_refreshFrequency()
{
    for (int i = 0; i < m_systems.count(); i++) {
        QUAVMAVLinkSystem* v = qobject_cast<QUAVMAVLinkSystem*>(m_systems.get(i));
        if (v) {
            for (int i=0; i < v->messages()->count(); i++) {
                QUAVMAVLinkMessage* m = qobject_cast<QUAVMAVLinkMessage*>(v->messages()->get(i));
                if (m) {m->updateFreq();}
            }
        }
    }
}

void MAVLinkInspectorController::m_receiveMessage(LinkInterface*, mavlink_message_t message)
{
    QUAVMAVLinkMessage* m = nullptr;
    QUAVMAVLinkSystem*  v = m_findVehicle(message.sysid);

    if (!v) {
        v = new QUAVMAVLinkSystem(this, message.sysid);
        m_systems.append(v);
        m_systemNames.append(tr("System %1").arg(message.sysid));
        emit systemsChanged();

        if (!m_activeSystem) {
            m_activeSystem = v;
            emit activeSystemChanged();
        }
    } else {
        m = v->findMessage(message.msgid, message.compid);
    }

    if (!m) {
        m = new QUAVMAVLinkMessage(this, &message);
        v->append(m);
    } else {
        m->update(&message);
    }
}

void MAVLinkInspectorController::setActiveSystem(int systemId)
{
    QUAVMAVLinkSystem* v = m_findVehicle(systemId);
    if (v != m_activeSystem) {
        m_activeSystem = v;
        emit activeSystemChanged();
    }
}
