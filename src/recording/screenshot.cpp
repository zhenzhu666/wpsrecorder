#include "screenshot.h"
#include "support/output_file.h"
#include <QtCore/QFileInfo>

namespace wpsrecorder {
QString saveScreenshot(const QImage& image, const QString& path) {
    if (image.isNull()) return "No capture frame is available";
    if (QFileInfo(path).suffix().compare("png", Qt::CaseInsensitive) != 0)
        return "Choose a .png screenshot path";
    QString error;
    auto file = createOutputFile(path, error);
    if (!file) return error;
    if (image.save(file.get(), "PNG") && file->flush()) return {};
    file->remove();
    return "Could not save PNG screenshot";
}
}
