#include "settings.h"
#include "recording/options.h"
#include <QtCore/QDir>
#include <QtCore/QFileInfo>
#include <QtCore/QSettings>
#include <QtCore/QStandardPaths>
#include <QtCore/QStringList>

namespace wpsrecorder {
QString settingsPath() {
    return QDir(QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation)).filePath("settings.ini");
}

RecorderSettings loadSettings(const QString& path) {
    const QSettings ini(path, QSettings::IniFormat);
    RecorderSettings result;
    result.outputDirectory = ini.value("outputDirectory").toString();
    const auto size = ini.value("resolution").toSize();
    if (!size.isEmpty() && size.width() <= 7680 && size.height() <= 4320 &&
        size.width() % 2 == 0 && size.height() % 2 == 0) result.resolution = size;
    const auto fps = ini.value("fps").toInt();
    if (fps >= 1 && fps <= 120) result.fps = fps;
    const auto audio = ini.value("audio").toString();
    if (QStringList{"none", "mic", "system", "mix"}.contains(audio)) result.audio = audio;
    const auto countdown = ini.value("countdown").toInt();
    if (countdown == 3 || countdown == 5) result.countdown = countdown;
    const auto bitrate = ini.value("bitrateKbps").toInt();
    if (bitrate > 0 && bitrate <= maxVideoBitrateKbps) result.bitrateKbps = bitrate;
    return result;
}

QString saveSettings(const QString& path, const RecorderSettings& settings) {
    if (!QDir().mkpath(QFileInfo(path).absolutePath())) return "Could not create the settings directory";
    QSettings ini(path, QSettings::IniFormat);
    ini.setValue("outputDirectory", settings.outputDirectory);
    ini.setValue("resolution", settings.resolution);
    ini.setValue("fps", settings.fps);
    ini.setValue("audio", settings.audio);
    ini.setValue("countdown", settings.countdown);
    ini.setValue("bitrateKbps", settings.bitrateKbps);
    ini.sync();
    return ini.status() == QSettings::NoError ? QString() : QString("Could not save settings");
}
}
