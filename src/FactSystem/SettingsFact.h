#pragma once

#include "Fact.h"

/// @brief A SettingsFact is Fact which holds a QSettings value.
class SettingsFact : public Fact
{
    Q_OBJECT

public:
    SettingsFact(QObject* parent = nullptr);
    SettingsFact(QString settingsGroup, FactMetaData* metaData, QObject* parent = nullptr);
    SettingsFact(const SettingsFact& other, QObject* parent = nullptr);

    const SettingsFact& operator=(const SettingsFact& other);

    Q_PROPERTY(bool visible MEMBER m_visible CONSTANT)

    // Must be called before any references to fact
    void setVisible(bool visible) { m_visible = visible; }

private slots:
    void m_rawValueChanged(QVariant value);

private:
    QString m_settingsGroup;
    bool    m_visible;
};
