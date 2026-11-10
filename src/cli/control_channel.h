#pragma once
#include "recording/options.h"
#include <QtCore/QJsonObject>
#include <QtCore/QStringList>
#include <atomic>
#include <functional>

namespace wpsrecorder {
QJsonObject launchWorker(const QStringList& arguments, const QString& executable = {},
                         const std::function<void(int)>& progress = {}, const std::atomic_bool* cancel = nullptr);
QJsonObject requestWorker(const QByteArray& command);
QString captureScreenshot(const RecordingOptions& options, bool synthetic, bool picker);
int runWorker(const RecordingOptions& options, const QString& startupChannel, bool synthetic, bool pickDisplay);
}
