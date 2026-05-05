#include "QUAVOptions.h"

#include <QtQml>

/// @file
///     @brief Core Plugin Interface for QGroundControl - Application Options
///     @author Gus Grubba <gus@auterion.com>

QUAVOptions::QUAVOptions(QObject* parent): QObject(parent)
{
    QQmlEngine::setObjectOwnership(this, QQmlEngine::CppOwnership);
}

QUAVFlyViewOptions* QUAVOptions::flyViewOptions(void)
{
    if (!m_defaultFlyViewOptions) {
        m_defaultFlyViewOptions = new QUAVFlyViewOptions(this);
    }
    return  m_defaultFlyViewOptions;
}

QUAVFlyViewOptions::QUAVFlyViewOptions(QUAVOptions* options, QObject* parent)
                   : QObject(parent)
                   , m_options(options)
{
    QQmlEngine::setObjectOwnership(this, QQmlEngine::CppOwnership);
}


