#pragma once

#include <QObject>

class QUAVOptions;

class QUAVFlyViewOptions : public QObject
{
    Q_OBJECT

public:
    QUAVFlyViewOptions(QUAVOptions* options, QObject* parent = nullptr);

    Q_PROPERTY(bool showInstrumentPanel READ showInstrumentPanel CONSTANT)
    Q_PROPERTY(bool showMapScale        READ showMapScale        CONSTANT)

protected:
    virtual bool showInstrumentPanel () const {return true;}
    virtual bool showMapScale        () const {return true;}

protected:
    QUAVOptions* m_options;
};

class QUAVOptions : public QObject
{
    Q_OBJECT

public:
    QUAVOptions(QObject* parent = nullptr);

    Q_PROPERTY(double  toolbarHeightMultiplier READ toolbarHeightMultiplier CONSTANT)


    Q_PROPERTY(QString firmwareUpgradeSinglURL READ firmwareUpgradeSingleURL CONSTANT)

    Q_PROPERTY(bool                multiVehicleEnabled     READ multiVehicleEnabled     NOTIFY multiVehicleEnabledChanged)
    Q_PROPERTY(bool                showFirmwareUpgrade     READ showFirmwareUpgrade     NOTIFY showFirmwareUpgradeChanged)
    Q_PROPERTY(float               devicePixelDensity      READ devicePixelDensity      NOTIFY devicePixelDensityChanged)
    Q_PROPERTY(bool                checkFirmwareVersion    READ checkFirmwareVersion    CONSTANT)

    Q_PROPERTY(QUAVFlyViewOptions* flyView                 READ flyViewOptions          CONSTANT)


    /// Main ToolBar Multiplier.
    /// @return Factor to use when computing toolbar height
    virtual double toolbarHeightMultiplier() { return 1.0f;}

    virtual bool showFirmwareUpgrade () const {return true;}
    virtual bool multiVehicleEnabled () const {return true;}

    virtual bool checkFirmwareVersion() const {return true;}

    /// If returned QString in non-empty it means that firmware upgrade will run in a mode which only
    /// supports downloading a single firmware file from the URL. It also supports custom install through
    /// the Advanced options.
    virtual QString firmwareUpgradeSingleURL () const { return QString(); }

    virtual float devicePixelDensity () const { return 0.0f; }

    virtual QUAVFlyViewOptions* flyViewOptions ();

signals:
    void showFirmwareUpgradeChanged (bool show);
    void multiVehicleEnabledChanged (bool multiVehicleEnabled);
    void devicePixelDensityChanged ();

protected:
    QUAVFlyViewOptions* m_defaultFlyViewOptions = nullptr;
};
