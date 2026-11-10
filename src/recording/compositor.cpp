#include "compositor.h"
#include <QtGui/QPainter>

namespace wpsrecorder {
QRect physicalRegion(const QRect& selection, const QSize& logical, const QSize& physical) {
    if (selection.isEmpty() || logical.isEmpty() || physical.isEmpty() ||
        !QRect(QPoint(), logical).contains(selection)) return {};
    const auto edge = [](int coordinate, int from, int to) {
        return qRound(double(coordinate) * to / from);
    };
    const QPoint origin(edge(selection.x(), logical.width(), physical.width()),
                        edge(selection.y(), logical.height(), physical.height()));
    const int right = edge(selection.x() + selection.width(), logical.width(), physical.width());
    const int bottom = edge(selection.y() + selection.height(), logical.height(), physical.height());
    return QRect(origin, QSize(right - origin.x(), bottom - origin.y()));
}

QImage composeFrame(const QImage& source, const QRect& region, const QSize& canvas) {
    if (source.isNull() || (!region.isNull() && (region.isEmpty() || !source.rect().contains(region)))) return {};
    const QImage cropped = region.isNull() ? source : source.copy(region);
    if (canvas.isEmpty() || cropped.size() == canvas) return cropped;
    const QImage fitted = cropped.scaled(canvas, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    QImage output(canvas, QImage::Format_RGB32);
    if (output.isNull()) return {};
    output.fill(Qt::black);
    QPainter painter(&output);
    painter.drawImage((canvas.width() - fitted.width()) / 2, (canvas.height() - fitted.height()) / 2, fitted);
    return output;
}
}
