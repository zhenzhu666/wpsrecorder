#pragma once
#include <QtCore/QSize>
#include <QtCore/QString>

namespace wpsrecorder {
struct RecorderSettings {
    QString outputDirectory;
    QSize resolution{1920, 1080};
    int fps = 30;
    QString audio = "none";
    int countdown = 0;
    int bitrateKbps = 0;
};
QString settingsPath();
RecorderSettings loadSettings(const QString& path);
QString saveSettings(const QString& path, const RecorderSettings& settings);
}
