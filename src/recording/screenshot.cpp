#include "screenshot.h"
#include "support/output_file.h"
#include <QtCore/QFileInfo>

namespace wpsrecorder {
QString saveScreenshot(const QImage& image, const QString& path) {
    if (image.isNull()) return "No capture frame is available";
    if (QFileInfo(path).suffix().compare("png", Qt::CaseInsensitive) != 0)
        return "Choose a .png screenshot path";
    if (const auto error = validateOutputPath(path); !error.isEmpty()) return error;
    QString error;
    auto file = createOutputFile(partialOutputPath(path), error);
    if (!file) return error;
    if (!image.save(file.get(), "PNG") || !file->flush()) {
        if (file->remove()) return "Could not save PNG screenshot. Check disk space or choose another folder.";
        return "Could not save PNG screenshot. Partial file: " + file->fileName();
    }
    file->close();
    if (file->error() != QFileDevice::NoError)
        return "Could not close PNG screenshot. Partial file: " + file->fileName();
    return publishOutputFile(*file, path);
}
}
