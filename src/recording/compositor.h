#pragma once
#include <QtGui/QImage>

namespace wpsrecorder {
QRect physicalRegion(const QRect& selection, const QSize& logical, const QSize& physical);
QImage composeFrame(const QImage& source, const QRect& region = {}, const QSize& canvas = {});
}
