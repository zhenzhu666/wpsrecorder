#pragma once
#include "recording/options.h"
#include <QtCore/QJsonObject>
#include <QtCore/QStringList>

namespace wpsrecorder {
QJsonObject launchWorker(const QStringList& arguments, const QString& executable = {});
QJsonObject requestWorker(const QByteArray& command);
QString captureScreenshot(const RecordingOptions& options, bool synthetic, bool picker);
int runWorker(const RecordingOptions& options, const QString& startupChannel, bool synthetic, bool pickDisplay);
}
