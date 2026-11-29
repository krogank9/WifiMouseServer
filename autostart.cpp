#include "autostart.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>
#include <QTextStream>

namespace {

const char *entryName = "WifiMouseServer";

QString exePath()
{
    return QDir::toNativeSeparators(QCoreApplication::applicationFilePath());
}

#if defined(Q_OS_WIN)

const char *runKey = "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run";

#else

QString entryFilePath()
{
#if defined(Q_OS_MAC)
    return QDir::homePath() + "/Library/LaunchAgents/io.github.wifimouse.WifiMouseServer.plist";
#else
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
            + "/autostart/WifiMouseServer.desktop";
#endif
}

QString entryFileContents()
{
#if defined(Q_OS_MAC)
    return QString(
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"
        "<plist version=\"1.0\">\n"
        "<dict>\n"
        "    <key>Label</key>\n"
        "    <string>io.github.wifimouse.WifiMouseServer</string>\n"
        "    <key>ProgramArguments</key>\n"
        "    <array>\n"
        "        <string>%1</string>\n"
        "        <string>--start-minimized</string>\n"
        "    </array>\n"
        "    <key>RunAtLoad</key>\n"
        "    <true/>\n"
        "</dict>\n"
        "</plist>\n").arg(exePath().toHtmlEscaped());
#else
    return QString(
        "[Desktop Entry]\n"
        "Type=Application\n"
        "Name=%1\n"
        "Comment=Desktop companion app for WifiMouse on Android\n"
        "Exec=\"%2\" --start-minimized\n"
        "Terminal=false\n"
        "X-GNOME-Autostart-enabled=true\n").arg(entryName, exePath());
#endif
}

#endif

}

namespace AutoStart {

bool isEnabled()
{
#if defined(Q_OS_WIN)
    QSettings run(runKey, QSettings::NativeFormat);
    return run.contains(entryName);
#else
    return QFile::exists(entryFilePath());
#endif
}

bool setEnabled(bool enabled)
{
#if defined(Q_OS_WIN)
    QSettings run(runKey, QSettings::NativeFormat);
    if(enabled)
        run.setValue(entryName, "\"" + exePath() + "\" --start-minimized");
    else
        run.remove(entryName);
    run.sync();
    return run.status() == QSettings::NoError;
#else
    QString path = entryFilePath();
    if(!enabled)
        return !QFile::exists(path) || QFile::remove(path);

    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    if(!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
        return false;
    QTextStream(&file) << entryFileContents();
    return true;
#endif
}

}
