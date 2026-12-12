// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QColor>
#include <QSettings>
#include <QStringList>
#include <QTime>

namespace FidanAppearance {
// PiOS has two palettes: neutral Dark and Light. The old green palette and the
// old green default accent are migrated to them when preferences are read.
inline QString defaultAccent() { return QStringLiteral("#3d8bfd"); }
inline bool green(const QColor &color) {
    return color.hslSaturationF() > 0.1 && color.hslHueF() >= 0.18 && color.hslHueF() < 0.46;
}
inline QString mode(QSettings &settings) {
    QString value=settings.value("appearance/themeMode",settings.value("appearance/darkTheme",true).toBool()?"dark":"light").toString();
    if(value=="green")value=QStringLiteral("dark");
    return QStringList{"light","dark","auto"}.contains(value)?value:QStringLiteral("dark");
}
inline QColor accent(QSettings &settings) {
    QColor value(settings.value("appearance/accentColor",defaultAccent()).toString());
    if(!value.isValid() || value.alpha()!=255 || green(value))value=QColor(defaultAccent());
    return value;
}
inline bool dark(const QString &mode) {
    return mode=="dark" || mode=="green" || (mode=="auto" && (QTime::currentTime().hour()<8 || QTime::currentTime().hour()>=19));
}
// The legacy palette is written in green-tinted hex values. Strip the tint from
// surfaces, borders and text; keep saturated status colours and alpha.
inline QColor color(const QString &value,const QString &mode,bool dark) {
    Q_UNUSED(mode)
    QColor result(value);
    if(!result.isValid())return result;
    const qreal hue=result.hslHueF(),saturation=result.hslSaturationF();
    if(green(result) || (saturation<0.55 && (hue<0 || (hue>=0.16 && hue<=0.76)))) {
        int grey=qGray(result.rgb());
        int alpha=result.alpha();
        if(dark) {
            if(grey<85)grey=qRound(grey*0.72);
            if(grey<62 && alpha>=160)alpha=255;
        }
        result.setRgb(grey,grey,grey,alpha);
    }
    return result;
}
// Legacy green accent values in QML stand for the user's accent colour.
inline bool isLegacyAccent(const QString &value) {
    const QString key=value.toUpper();
    return key=="#63DE8A" || key=="#63DE87" || key=="#2BA85B" || key=="#207243" || key=="#69D950" || key=="#8ADB57";
}
inline bool isLegacyAccentShade(const QString &value) {
    const QString key=value.toUpper();
    return key=="#28533E" || key=="#315F46" || key=="#397D58" || key=="#28543D" || key=="#347551";
}
}
