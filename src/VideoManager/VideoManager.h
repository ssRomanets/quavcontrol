#ifndef VideoManager_H
#define VideoManager_H

#include <QObject>

#include "QUAVApplication.h"
#include "QUAVToolbox.h"

class VideoManager : public QUAVTool
{
    Q_OBJECT

public:
    VideoManager (QUAVApplication* app, QUAVToolbox* toolbox);
    virtual  ~VideoManager();

    Q_PROPERTY(bool fullScreen READ fullScreen WRITE setFullScreen NOTIFY fullScreenChanged)

    virtual void setFullScreen (bool f);

    virtual bool fullScreen() { return m_fullScreen;}

    // Override from QUAVToolbox
    virtual void setToolbox (QUAVToolbox* toolbox);

signals:
    void fullScreenChanged();

protected:
    bool m_fullScreen = false;
};


#endif
