#pragma once
#include <QtCore/QString>

class QWidget;

namespace wpsrecorder {
void showMediaEditor(QWidget* parent, const QString& initialFile);
void showSavedFolder(QWidget* parent, const QString& filename);
}
