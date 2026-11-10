#pragma once
#include <QtGui/QImage>

namespace wpsrecorder {
QString saveScreenshot(const QImage& image, const QString& path);
}
