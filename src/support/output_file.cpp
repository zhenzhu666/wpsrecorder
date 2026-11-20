#include "output_file.h"
#include <QtCore/QDir>
#include <QtCore/QCryptographicHash>
#include <QtCore/QFileInfo>
#include <QtCore/QRegularExpression>
#include <windows.h>

namespace wpsrecorder {
namespace {
std::wstring nativePath(const QString& path) {
    const auto native = QDir::toNativeSeparators(QDir::cleanPath(path));
    return (native.startsWith("\\\\") ? "\\\\?\\UNC\\" + native.mid(2) : "\\\\?\\" + native).toStdWString();
}
}

QString validateOutputDirectory(const QString& path) {
    const QFileInfo parent(path);
    if (!parent.exists() || !parent.isDir() || !parent.isWritable())
        return "Output directory is missing or not writable. Choose an existing writable folder.";
    const auto absolute = parent.absoluteFilePath();
    const HANDLE directory = CreateFileW(nativePath(absolute).c_str(), FILE_ADD_FILE,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    if (directory == INVALID_HANDLE_VALUE) {
        const auto error = GetLastError();
        return QString("Cannot create files in %1 (Windows error %2). Use Browse to choose a writable folder.")
            .arg(absolute).arg(error);
    }
    CloseHandle(directory);
    return {};
}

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
    if (info.exists() || info.isSymLink())
        return "Output already exists; refusing to overwrite. Choose a new filename.";
    return validateOutputDirectory(info.absolutePath());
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

QString partialOutputPath(const QString& destination) {
    const QFileInfo info(destination);
    if (info.fileName().size() <= 250) return destination + ".part";
    const auto digest = QCryptographicHash::hash(info.fileName().toCaseFolded().toUtf8(),
                                                QCryptographicHash::Sha256).toHex();
    return info.dir().filePath(".wpsrecorder-" + QString::fromLatin1(digest) + ".part");
}

QString publishOutputFile(QFile& part, const QString& destination) {
    const auto path = nativePath(part.fileName());
    const auto final = nativePath(destination);
    if (MoveFileExW(path.c_str(), final.c_str(), MOVEFILE_WRITE_THROUGH)) return {};
    const auto error = GetLastError();
    return QString("Cannot publish the final file (Windows error %1); partial kept at %2")
        .arg(error).arg(part.fileName());
}
}
