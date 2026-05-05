/****************************************************************************
 *
 * (c) 2009-2020 QGROUNDCONTROL PROJECT <http://www.qgroundcontrol.org>
 *
 * QGroundControl is licensed according to the terms in the file
 * COPYING.md in the root of the source code directory.
 *
 ****************************************************************************/


/// @file
///     @author Gus Grubba <gus@auterion.com>

#ifndef ScreenToolsController_H
#define ScreenToolsController_H

#include "QUAVApplication.h"
#include <QQuickItem>
#include <QCursor>

/*!
    @brief Screen helper tools for QML widgets
*/

/// This Qml control is used to return screen parameters
class ScreenToolsController : public QQuickItem
{
    Q_OBJECT
public:
    ScreenToolsController();

    Q_PROPERTY(bool     isAndroid           READ isAndroid         CONSTANT)
    Q_PROPERTY(bool     isiOS               READ isiOS             CONSTANT)
    Q_PROPERTY(bool     isMobile            READ isMobile          CONSTANT)
    Q_PROPERTY(QString  normalFontFamily    READ normalFontFamily  CONSTANT)
    Q_PROPERTY(QString  boldFontFamily      READ boldFontFamily    CONSTANT)

    bool    isMobile         () const { return quavApp()->fakeMobile(); }
    bool    isAndroid        () const { return false; }
    bool    isiOS            () const { return false; }

    QString normalFontFamily () const;
    QString boldFontFamily   () const;
};

#endif
