#ifndef QUAVToolbox_h
#define QUAVToolbox_h

#include <QObject>

class FirmwarePluginManager;
class JoystickManager;
class LinkManager;
class MAVLinkProtocol;
class MultiVehicleManager;
class VideoManager;
class QUAVApplication;
class QUAVPositionManager;
class QUAVCorePlugin;
class SettingsManager;

/// This is used to manage all of our top level services/tools
class QUAVToolbox : public QObject {
    Q_OBJECT

public:
    QUAVToolbox(QUAVApplication* app);

    FirmwarePluginManager* firmwarePluginManager   () { return m_firmwarePluginManager;}
    JoystickManager*       joystickManager         () { return m_joystickManager;      }
    LinkManager*           linkManager             () { return m_linkManager;          }
    MAVLinkProtocol*       mavlinkProtocol         () { return m_mavlinkProtocol;      }
    MultiVehicleManager*   multiVehicleManager     () { return m_multiVehicleManager;  }
    VideoManager*          videoManager            () { return m_videoManager;         }
    QUAVPositionManager*   quavPositionManager     () { return m_quavPositionManager;  }
    QUAVCorePlugin*        corePlugin              () { return m_corePlugin;           }
    SettingsManager*       settingsManager         () { return m_settingsManager;      }

private:
    void setChildToolboxes(void);
    void m_scanAndLoadPlugins(QUAVApplication *app);

    FirmwarePluginManager* m_firmwarePluginManager = nullptr;
    JoystickManager*       m_joystickManager       = nullptr;
    LinkManager*           m_linkManager           = nullptr;
    MAVLinkProtocol*       m_mavlinkProtocol       = nullptr;
    MultiVehicleManager*   m_multiVehicleManager   = nullptr;
    VideoManager*          m_videoManager          = nullptr;
    QUAVPositionManager*   m_quavPositionManager   = nullptr;
    QUAVCorePlugin*        m_corePlugin            = nullptr;
    SettingsManager*       m_settingsManager       = nullptr;

    friend class QUAVApplication;
};

/// This is the base class for all tools
class QUAVTool : public QObject {
    Q_OBJECT

public:
    // All tools must be parented to the QGCToolbox and go through a two phase creation. In the constructor the toolbox
    // should only be passed to QGCTool constructor for correct parenting. It should not be referenced or set in the
    // protected member. Then in the second phase of setToolbox calls is where you can reference the toolbox.
    QUAVTool(QUAVApplication* app, QUAVToolbox* toolbox);

    // If you override this method, you must call the base class.
    virtual void setToolbox(QUAVToolbox* toolbox);

protected:
    QUAVApplication* m_app;
    QUAVToolbox*     m_toolbox;
};

#endif
