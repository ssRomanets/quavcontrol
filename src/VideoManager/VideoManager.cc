#include "VideoManager.h"

#include <QQmlEngine>

VideoManager::VideoManager(QUAVApplication* app, QUAVToolbox* toolbox)
            : QUAVTool(app, toolbox)
{
}

VideoManager::~VideoManager()
{
}

void VideoManager::setToolbox(QUAVToolbox* toolbox)
{
    QUAVTool::setToolbox(toolbox);
    QQmlEngine::setObjectOwnership(this, QQmlEngine::CppOwnership);
    qmlRegisterUncreatableType<VideoManager>("QUAVControl.VideoManager", 1, 0, "VideoManager", "Reference only");
}

void VideoManager::setFullScreen(bool f)
{
    if (f) {}
    m_fullScreen = f;
    emit fullScreenChanged();
}





