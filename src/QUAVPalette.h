#ifndef QUAVPALETTE_H
#define QUAVPALETTE_H

#include <QObject>
#include <QColor>
#include <QMap>

#define DECLARE_QUAV_COLOR(name, lightDisabled, lightEnabled, darkDisabled, darkEnabled) \
    { \
        PaletteColorInfo_t colorInfo = { \
            { QColor(lightDisabled), QColor(lightEnabled) }, \
            { QColor(darkDisabled), QColor(darkEnabled) } \
        }; \
        quavApp()->toolbox()->corePlugin()->paletteOverride(#name, colorInfo); \
        m_colorInfoMap[Light][ColorGroupEnabled][QStringLiteral(#name)] = colorInfo[Light][ColorGroupEnabled]; \
        m_colorInfoMap[Light][ColorGroupDisabled][QStringLiteral(#name)] = colorInfo[Light][ColorGroupDisabled]; \
        m_colorInfoMap[Dark][ColorGroupEnabled][QStringLiteral(#name)] = colorInfo[Dark][ColorGroupEnabled]; \
        m_colorInfoMap[Dark][ColorGroupDisabled][QStringLiteral(#name)] = colorInfo[Dark][ColorGroupDisabled]; \
        m_colors << #name; \
    }


#define DECLARE_QUAV_NONTHEMED_COLOR(name, disabledColor, enabledColor) \
    { \
        PaletteColorInfo_t colorInfo = { \
            { QColor(disabledColor), QColor(enabledColor) }, \
            { QColor(disabledColor), QColor(enabledColor) } \
        }; \
        quavApp()->toolbox()->corePlugin()->paletteOverride(#name, colorInfo); \
        m_colorInfoMap[Light][ColorGroupEnabled][QStringLiteral(#name)] = colorInfo[Light][ColorGroupEnabled]; \
        m_colorInfoMap[Light][ColorGroupDisabled][QStringLiteral(#name)] = colorInfo[Light][ColorGroupDisabled]; \
        m_colorInfoMap[Dark][ColorGroupEnabled][QStringLiteral(#name)] = colorInfo[Dark][ColorGroupEnabled]; \
        m_colorInfoMap[Dark][ColorGroupDisabled][QStringLiteral(#name)] = colorInfo[Dark][ColorGroupDisabled]; \
        m_colors << #name; \
    }

#define DEFINE_QUAV_COLOR(NAME, SETNAME) \
    Q_PROPERTY(QColor NAME READ NAME WRITE SETNAME NOTIFY paletteChanged) \
    Q_PROPERTY(QStringList NAME ## Colors READ NAME ## Colors NOTIFY paletteChanged) \
    QColor NAME() const { return m_colorInfoMap[m_theme][m_colorGroupEnabled  ? ColorGroupEnabled : ColorGroupDisabled][QStringLiteral(#NAME)]; } \
    QStringList NAME ## Colors() const { \
        QStringList c; \
        c << m_colorInfoMap[Light][ColorGroupEnabled][QStringLiteral(#NAME)].name(QColor::HexRgb); \
        c << m_colorInfoMap[Light][ColorGroupDisabled][QStringLiteral(#NAME)].name(QColor::HexRgb); \
        c << m_colorInfoMap[Dark][ColorGroupEnabled][QStringLiteral(#NAME)].name(QColor::HexRgb); \
        c << m_colorInfoMap[Dark][ColorGroupDisabled][QStringLiteral(#NAME)].name(QColor::HexRgb); \
        return c; \
    } \
    void SETNAME(const QColor& color) { m_colorInfoMap[m_theme][m_colorGroupEnabled  ? ColorGroupEnabled : ColorGroupDisabled][QStringLiteral(#NAME)] = color; m_signalPaletteChangeToAll(); }


class QUAVPalette : public QObject
{
    Q_OBJECT

public:
    enum ColorGroup { ColorGroupDisabled = 0, ColorGroupEnabled, cMaxColorGroup};
    enum Theme { Light = 0, Dark, cMaxTheme};
    Q_ENUM(Theme)

    typedef QColor PaletteColorInfo_t[cMaxTheme][cMaxColorGroup];

    Q_PROPERTY(Theme       globalTheme       READ globalTheme       WRITE setGlobalTheme       NOTIFY paletteChanged)
    Q_PROPERTY(bool        colorGroupEnabled READ colorGroupEnabled WRITE setColorGroupEnabled NOTIFY paletteChanged)
    Q_PROPERTY(QStringList colors            READ colors            CONSTANT)

    DEFINE_QUAV_COLOR(window,              setWindow)
    DEFINE_QUAV_COLOR(windowShadeLight,    setWindowShadeLight)
    DEFINE_QUAV_COLOR(windowShade,         setWindowShade)
    DEFINE_QUAV_COLOR(windowShadeDark,     setWindowShadeDark)
    DEFINE_QUAV_COLOR(text,                setText)
    DEFINE_QUAV_COLOR(button,              setButton)
    DEFINE_QUAV_COLOR(buttonText,          setButtonText)
    DEFINE_QUAV_COLOR(buttonHighlight,     setButtonHighlight)
    DEFINE_QUAV_COLOR(buttonHighlightText, setButtonHighlightText)

    DEFINE_QUAV_COLOR(primaryButton,       setPrimaryButton)
    DEFINE_QUAV_COLOR(primaryButtonText,   setPrimaryButtonText)
    DEFINE_QUAV_COLOR(brandingPurple,      setBrandingPurple)
    DEFINE_QUAV_COLOR(toolbarBackground,   setToolbarBackground)

    QUAVPalette(QObject* parent = nullptr);
    ~QUAVPalette();

    QStringList colors          () const { return m_colors;}
    bool colorGroupEnabled      () const { return m_colorGroupEnabled;}
    void setColorGroupEnabled    (bool enabled);

    static Theme globalTheme    () {return m_theme;}
    static void  setGlobalTheme (Theme newTheme);

signals:
    void paletteChanged();

private:
    static void m_buildMap();
    static void m_signalPaletteChangeToAll();
           void m_signalPaletteChanged();

    static Theme       m_theme;
    bool               m_colorGroupEnabled;
    static QStringList m_colors;

    static QMap<int, QMap<int, QMap<QString, QColor>>> m_colorInfoMap;
    static QList<QUAVPalette*> m_paletteObjects;
};

#endif // QUAVPALETTE_H
