#pragma once
#include <QtCore/QList>
#include <QtCore/QString>

namespace wpsrecorder {
struct EditClip {
    QString path;
    double start = 0;
    double end = 0;
};
QString validateEditRange(double start, double end, double duration);
}
