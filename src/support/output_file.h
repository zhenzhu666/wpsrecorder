#pragma once
#include <QtCore/QFile>
#include <memory>

namespace wpsrecorder {
QString validateOutputDirectory(const QString& path);
QString validateOutputPath(const QString& path);
std::unique_ptr<QFile> createOutputFile(const QString& path, QString& error);
QString partialOutputPath(const QString& destination);
QString publishOutputFile(QFile& part, const QString& destination);
}
