#include "gui_text.h"
#include <QtCore/QCoreApplication>
#include <QtCore/QRegularExpression>
#include <QtGui/QTextDocument>
#include <QtWidgets/QLabel>

namespace wpsrecorder {
namespace {
QString diagnostic(const char* source) {
    return QCoreApplication::translate("RecorderError", source);
}
}

QString localizedError(const QString& detail) {
    if (detail.isEmpty()) return {};
    const auto exact = diagnostic(detail.toUtf8().constData());
    if (exact != detail) return exact;

    const char* unavailable = "Operation failed. Hover over this message for technical details.";
    const auto fallback = diagnostic(unavailable);
    if (fallback == unavailable) return detail;

    const QString partial = "; inspect the partial file: ";
    const auto partialAt = detail.lastIndexOf(partial);
    if (partialAt >= 0)
        return diagnostic("%1 Partial file kept at %2.").arg(
            localizedError(detail.left(partialAt)), detail.mid(partialAt + partial.size()));

    static const QRegularExpression directory(R"(^Cannot create files in (.+) \(Windows error (\d+)\)\. Use Browse to choose a writable folder\.$)");
    if (const auto match = directory.match(detail); match.hasMatch())
        return diagnostic("Cannot create files in %1 (Windows error %2). Use Browse to choose a writable folder.")
            .arg(match.captured(1), match.captured(2));

    static const QRegularExpression publish(R"(^Cannot publish the final file \(Windows error (\d+)\); partial kept at (.+)$)");
    if (const auto match = publish.match(detail); match.hasMatch())
        return diagnostic("Cannot publish the final file (Windows error %1); partial kept at %2")
            .arg(match.captured(1), match.captured(2));

    for (const char* source : {
             "A partial file already exists. Choose a new filename. Retained file: %1",
             "Could not save PNG screenshot. Partial file: %1",
             "Could not close PNG screenshot. Partial file: %1"}) {
        const auto prefix = QString::fromLatin1(source).chopped(2);
        if (detail.startsWith(prefix)) return diagnostic(source).arg(detail.mid(prefix.size()));
    }
    const QString partialOpen = "Cannot open partial file ";
    if (detail.startsWith(partialOpen)) {
        const auto end = detail.indexOf(": ", partialOpen.size());
        if (end > partialOpen.size())
            return diagnostic("Cannot open partial file %1.").arg(detail.mid(partialOpen.size(), end - partialOpen.size()));
    }
    if (detail.startsWith("Choose the requested window in the Windows picker ("))
        return diagnostic("Choose the requested window in the Windows picker.");

    // Windows and FFmpeg append their own technical description to our operation name.
    static const QRegularExpression code(R"( \((0x[0-9a-fA-F]+)\)(?:: |$))");
    const auto match = code.match(detail);
    const auto colon = detail.indexOf(": ");
    const auto split = match.hasMatch() ? match.capturedStart() : colon;
    if (split > 0) {
        const auto operation = detail.left(split);
        const auto label = diagnostic(operation.toUtf8().constData());
        if (label != operation)
            return match.hasMatch() ? diagnostic("%1 (error code %2)").arg(label, match.captured(1)) : label;
    }
    return fallback;
}

void showDiagnostic(QLabel& label, const QString& detail, const QString& success) {
    label.setText(detail.isEmpty() ? success : localizedError(detail));
    label.setToolTip(detail.isEmpty() ? QString() : Qt::convertFromPlainText(detail));
}
}
