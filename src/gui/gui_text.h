#pragma once
#include <QtCore/QString>

class QLabel;

namespace wpsrecorder {
QString localizedError(const QString& detail);
void showDiagnostic(QLabel& label, const QString& detail, const QString& success = {});
}
