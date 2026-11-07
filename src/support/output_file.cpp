#include "output_file.h"
#include <QtCore/QDir>
#include <QtCore/QFileInfo>
#include <QtCore/QRegularExpression>

namespace wpsrecorder {
QString validateOutputPath(const QString& path) {
    const QString normalized = QDir::fromNativeSeparators(path);
    static const QRegularExpression absolute(R"(^([A-Za-z]:/|//[^/]+/[^/]+/))");
    static const QRegularExpression illegal(R"([<>:"/\\|?*\x00-\x1f])");
    static const QRegularExpression reserved(QString::fromUtf8(R"(^(CON|PRN|AUX|NUL|CONIN\$|CONOUT\$|COM[1-9¹²³]|LPT[1-9¹²³])$)"));
    if (!absolute.match(normalized).hasMatch() || normalized.startsWith("//?/") || normalized.startsWith("//./") || normalized.contains(QChar('\0')))
        return "An absolute regular file path is required";
    const QString leaf = normalized.section('/', -1);
    if (leaf.isEmpty() || leaf.endsWith(' ') || leaf.endsWith('.') || illegal.match(leaf).hasMatch() ||
            reserved.match(leaf.section('.', 0, 0).trimmed().toUpper()).hasMatch())
        return "Invalid Windows output filename";
    const QFileInfo info(QDir::cleanPath(normalized));
    if (info.exists() || info.isSymLink()) return "Output already exists; refusing to overwrite";
    const QFileInfo parent(info.absolutePath());
    if (!parent.exists() || !parent.isDir() || !parent.isWritable()) return "Output directory is missing or not writable";
    return {};
}

std::unique_ptr<QFile> createOutputFile(const QString& path, QString& error) {
    error = validateOutputPath(path);
    if (!error.isEmpty()) return {};
    auto file = std::make_unique<QFile>(QDir::cleanPath(QDir::fromNativeSeparators(path)));
    // NewOnly makes the OS arbitrate races after the earlier metadata checks.
    if (!file->open(QIODevice::WriteOnly | QIODevice::NewOnly)) {
        error = file->errorString();
        return {};
    }
    return file;
}
}
