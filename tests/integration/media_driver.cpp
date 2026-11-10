#include "media/export_job.h"
#include <QtCore/QCoreApplication>
#include <QtCore/QTextStream>

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    const auto args = app.arguments();
    if (args.size() < 6 || args[1] != "export" || (args.size() - 3) % 3) return 2;
    QList<wpsrecorder::EditClip> clips;
    for (int i = 3; i < args.size(); i += 3) {
        bool fromOk = false, toOk = false;
        const double start = args[i + 1].toDouble(&fromOk);
        const double end = args[i + 2].toDouble(&toOk);
        if (!fromOk || !toOk) return 2;
        clips.append({args[i], start, end});
    }
    const auto error = wpsrecorder::exportMedia(clips, args[2]);
    if (error.isEmpty()) return 0;
    QTextStream(stderr) << error << Qt::endl;
    return 1;
}
