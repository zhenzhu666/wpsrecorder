#pragma once
#include <QtCore/QRect>
#include <QtCore/QString>

class QWidget;

namespace wpsrecorder {
QRect selectPrimaryRegion(QWidget* parent);
quintptr selectCaptureWindow(QWidget* parent);
}
