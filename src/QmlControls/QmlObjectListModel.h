#ifndef QMLOBJECTLISTMODEL_H
#define QMLOBJECTLISTMODEL_H

#include <QAbstractListModel>

class QmlObjectListModel : public QAbstractListModel
{
    Q_OBJECT

public:
    QmlObjectListModel(QObject* parent = nullptr);
    ~QmlObjectListModel() override ;

    Q_PROPERTY(int count READ count NOTIFY countChanged)

    /// Returns true if any of the items in the list are dirty. Requires each object to have
    /// a dirty property and dirtyChanged signal.
    Q_PROPERTY(bool dirty READ dirty WRITE setDirty NOTIFY dirtyChanged)

    Q_INVOKABLE QObject* get(int index);

    // Property accessors
    int   count  () const;
    bool  dirty  () const { return m_dirty;}

    void     setDirty (bool dirty);
    void     append   (QObject* object);
    void     clear    ();
    QObject* removeAt (int i);
    void     insert   (int i, QObject* object);

    QObject*       operator[]   (int i);
    const QObject* operator[]   (int i) const;
    QList<QObject*>* objectList () { return &m_objectList;}

    /// Clears the list and calls deleteLater on each entry
    void clearAndDeleteContents ();

    void beginReset ();
    void endReset   ();

signals:
    void countChanged (int count);
    void dirtyChanged (bool dirtyChanged);

private slots:
    void m_childDirtyChanged (bool dirty);

private:
    // Overrides from QAbstractListModel
    int      rowCount   (const QModelIndex& parent = QModelIndex())                            const override;
    QVariant data       (const QModelIndex& index  , int role = Qt::DisplayRole)               const override;
    bool     insertRows (int position, int rows, const QModelIndex& index = QModelIndex())           override;
    bool     removeRows (int position, int rows, const QModelIndex& index = QModelIndex())           override;
    bool     setData    (const QModelIndex & index, const QVariant & value, int role = Qt::EditRole) override;
    QHash<int, QByteArray> roleNames(void) const override;

private:
    QList<QObject*> m_objectList;

    bool m_dirty;
    bool m_skipDirtyFirstItem;
    bool m_externalBeginResetModel;

    static const int ObjectRole;
    static const int TextRole;
};

#endif // QMLOBJECTLISTMODEL_H



