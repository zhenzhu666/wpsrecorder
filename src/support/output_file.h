#pragma once
#include <QtCore/QFile>
#include <memory>

namespace wpsrecorder {
QString validateOutputPath(const QString& path);
std::unique_ptr<QFile> createOutputFile(const QString& path, QString& error);
}
