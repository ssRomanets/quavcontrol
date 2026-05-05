#include "QmlObjectListModel.h"

#include <QDebug>
#include <QQmlEngine>

const int QmlObjectListModel::ObjectRole = Qt::UserRole;
const int QmlObjectListModel::TextRole   = Qt::UserRole+1;

QmlObjectListModel::QmlObjectListModel(QObject* parent)
                  : QAbstractListModel        (parent)
                  , m_dirty                   (false)
                  , m_skipDirtyFirstItem      (false)
                  , m_externalBeginResetModel (false)
{
}

QmlObjectListModel::~QmlObjectListModel(){}

QObject* QmlObjectListModel::get(int index)
{
    if (index < 0 || index >= m_objectList.count()) { return nullptr;}
    return m_objectList[index];
}

int QmlObjectListModel::rowCount(const QModelIndex& parent) const
{
    Q_UNUSED(parent);
    return m_objectList.count();
}

QVariant QmlObjectListModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid())                                       { return QVariant();}
    if (index.row() < 0 || index.row() >= m_objectList.count()) { return QVariant();}

    if      (role == ObjectRole) { return QVariant::fromValue(m_objectList[index.row()]); }
    else if (role == TextRole)   { return QVariant::fromValue(m_objectList[index.row()]->objectName()); }
    else                         { return QVariant();}
}

QHash<int, QByteArray> QmlObjectListModel::roleNames(void) const
{
    QHash<int, QByteArray> hash;
    hash[ObjectRole] = "object";
    hash[TextRole] = "text";
    return hash;
}

bool QmlObjectListModel::setData(const QModelIndex& index, const QVariant& value, int role)
{
    if (index.isValid() && role == ObjectRole) {
        m_objectList.replace(index.row(), value.value<QObject*>());
        emit dataChanged(index, index);
        return true;
    }
    return false;
}

bool QmlObjectListModel::insertRows(int position, int rows, const QModelIndex& parent)
{
    Q_UNUSED(parent);
    if (position < 0 || position > m_objectList.count() + 1) {
        qWarning()<<"Invalid position position:count"<<position<<m_objectList.count();
    }

    beginInsertRows(QModelIndex(), position, position + rows-1);
    endInsertRows();
    emit countChanged(count());
    return true;
}

bool QmlObjectListModel::removeRows(int position, int rows, const QModelIndex& parent)
{
    Q_UNUSED(parent);
    if (position < 0 || position >= m_objectList.count()) {
        qWarning()<<"Invalid position position:count"<<position<<m_objectList.count();
    } else if (position + rows > m_objectList.count()) {
        qWarning()<<"Invalid rows position:rows:count"<<position<<rows<<m_objectList.count();
    }

    beginRemoveRows(QModelIndex(), position, position + rows - 1);
    for (int row=0; row<rows; row++) {m_objectList.removeAt(position);}
    endRemoveRows();
    emit countChanged(count());
    return true;
}

QObject* QmlObjectListModel::operator[](int index)
{
    if (index < 0 || index >= m_objectList.count()) { return nullptr;}
    return m_objectList[index];
}

const QObject* QmlObjectListModel::operator[](int index) const
{
    if (index < 0 || index >= m_objectList.count()) { return nullptr;}
    return m_objectList[index];
}

void QmlObjectListModel::clear()
{
    if(!m_externalBeginResetModel) {
        beginResetModel();
    }
    m_objectList.clear();
    if (m_externalBeginResetModel) {
        endResetModel();
        emit countChanged(count());
    }
}

void QmlObjectListModel::insert(int i, QObject* object)
{
    if (i < 0 || i > m_objectList.count()) {
        qWarning()<<"Invalid index index:count"<<i<<m_objectList.count();
    }

    if (object) {
        QQmlEngine::setObjectOwnership(object, QQmlEngine::CppOwnership);
        // Look for a dirtyChanged signal on the object
        if (object->metaObject()->indexOfSignal(QMetaObject::normalizedSignature("dirtyChanged(bool)")) != -1) {
            if (!m_skipDirtyFirstItem || i != 0) {
                QObject::connect(object, SIGNAL(dirtyChanged(bool)), this, SLOT(m_childDirtyChanged(bool)));
            }
        }
    }
    m_objectList.insert(i, object);
    insertRows(i, 1);
    setDirty(true);
}

QObject* QmlObjectListModel::removeAt(int i)
{
    QObject* removedObject = m_objectList[i];
    if (removedObject) {
        // Look for a dirtyChanged signal on the object
        if (m_objectList[i]->metaObject()->indexOfSignal(QMetaObject::normalizedSignature("dirtyChanged(bool)")) != -1) {
            if (!m_skipDirtyFirstItem || i != 0) {
                QObject::disconnect(m_objectList[i], SIGNAL(dirtyChanged(bool)), this, SLOT(m_childDirtyChanged(bool)));
            }
        }
    }
    removeRows(i, 1);
    setDirty(true);
    return removedObject;
}

void QmlObjectListModel::append(QObject* object)
{
    insert(m_objectList.count(), object);
}

int QmlObjectListModel::count() const { return rowCount();}

void QmlObjectListModel::setDirty(bool dirty)
{
    if (m_dirty != dirty){
        m_dirty = dirty;
        if (!dirty) {
            // Need to clear dirty from all children
            for (QObject* object: m_objectList) {
                if (object->property("dirty").isValid()) {
                    object->setProperty("dirty", false);
                }
            }
        }
        emit dirtyChanged(m_dirty);
    }
}

void QmlObjectListModel::m_childDirtyChanged (bool dirty)
{
    m_dirty |= dirty;
    // We want to emit dirtyChanged even if the actual value of _dirty didn't change. It can be a useful
    // signal to know when a child has changed dirty state
    emit dirtyChanged(m_dirty);
}

void QmlObjectListModel::clearAndDeleteContents()
{
    beginResetModel();
    for (int i=0; i < m_objectList.count(); i++) {m_objectList[i]->deleteLater();}
    clear();
    endResetModel();
}

void QmlObjectListModel::beginReset()
{
    if (m_externalBeginResetModel) { qWarning()<<"QmlObjectListModel::beginReset already set";}
    m_externalBeginResetModel = true;
    beginResetModel();
}

void QmlObjectListModel::endReset()
{
    if (m_externalBeginResetModel) { qWarning()<<"QmlObjectListModel::endReset begin not set";}
    m_externalBeginResetModel = true;
    endResetModel();
}
