#pragma once
#include "recording/options.h"
#include <QtCore/QJsonObject>
#include <QtCore/QStringList>

namespace wpsrecorder {
QJsonObject launchWorker(const QStringList& arguments);
QJsonObject requestWorker(const QByteArray& command);
int runWorker(const RecordingOptions& options, const QString& startupChannel, bool synthetic, bool pickDisplay);
}
