#include "Settings.h"

#include <QDir>
#include <QSettings>
#include <QStandardPaths>

namespace {
QString &iniPath()
{
    static QString path;
    return path;
}

QString effectiveIniPath()
{
    if (!iniPath().isEmpty())
        return iniPath();
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) +
           QStringLiteral("/doublecmd/mdview.ini");
}
} // namespace

void MdSettings::setIniPath(const QString &path)
{
    iniPath() = path;
}

MdSettings &MdSettings::get()
{
    static MdSettings *s = [] {
        auto *st = new MdSettings;
        QSettings ini(effectiveIniPath(), QSettings::IniFormat);
        ini.beginGroup(QStringLiteral("MDView"));
        st->zoom = qBound(30, ini.value(QStringLiteral("Zoom"), st->zoom).toInt(), 400);
        st->theme = qBound(0, ini.value(QStringLiteral("Theme"), st->theme).toInt(), 2);
        st->toc = ini.value(QStringLiteral("Toc"), st->toc).toBool();
        st->tocWidth = qBound(80, ini.value(QStringLiteral("TocWidth"), st->tocWidth).toInt(), 1200);
        st->remoteImages = ini.value(QStringLiteral("RemoteImages"), st->remoteImages).toBool();
        st->limitWidth = ini.value(QStringLiteral("LimitWidth"), st->limitWidth).toBool();
        return st;
    }();
    return *s;
}

void MdSettings::save() const
{
    QSettings ini(effectiveIniPath(), QSettings::IniFormat);
    ini.beginGroup(QStringLiteral("MDView"));
    ini.setValue(QStringLiteral("Zoom"), zoom);
    ini.setValue(QStringLiteral("Theme"), theme);
    ini.setValue(QStringLiteral("Toc"), toc);
    ini.setValue(QStringLiteral("TocWidth"), tocWidth);
    ini.setValue(QStringLiteral("RemoteImages"), remoteImages);
    ini.setValue(QStringLiteral("LimitWidth"), limitWidth);
}
