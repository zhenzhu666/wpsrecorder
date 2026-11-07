#include "recording/encoder.h"
#include <QtCore/QCoreApplication>
#include <QtCore/QTextStream>

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    const auto args = app.arguments();
    if (args.size() != 7) return 2;
    QFile source(args[1]);
    if (!source.open(QIODevice::ReadOnly) || source.size() % 1024 != 0) return 2;
    wpsrecorder::RecordingOptions options;
    options.output = args[2];
    options.width = args[3].toInt();
    options.height = args[4].toInt();
    options.fps = args[5].toDouble();
    options.bitrateKbps = args[6].toDouble();
    wpsrecorder::VideoWriter writer;
    auto error = writer.open(options);
    while (error.isEmpty() && !source.atEnd()) {
        const auto bytes = source.read(1024);
        if (bytes.size() != 1024) return 2;
        const QImage frame(reinterpret_cast<const uchar*>(bytes.constData()), 16, 16, QImage::Format_RGB32);
        error = writer.write(frame);
    }
    if (error.isEmpty()) error = writer.finish();
    if (error.isEmpty()) return 0;
    QTextStream(stderr) << error << Qt::endl;
    return 1;
}
