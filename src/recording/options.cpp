#include "options.h"
#include "support/output_file.h"
#include <QtCore/QFileInfo>
#include <QtCore/QStringList>
#include <cmath>
#include <limits>

namespace wpsrecorder {
QString validateOptions(const RecordingOptions& options) {
    if (options.width <= 0 || options.height <= 0 || options.width % 2 || options.height % 2)
        return "Resolution must have positive even dimensions";
    if (static_cast<qint64>(options.width) * options.height > std::numeric_limits<int>::max() / 4)
        return "Resolution exceeds the supported image buffer size";
    const auto positiveFinite = [](double value) { return std::isfinite(value) && value > 0; };
    if (!positiveFinite(options.fps)) return "Frame rate must be finite and positive";
    if (options.bitrateKbps && !positiveFinite(*options.bitrateKbps)) return "Bitrate must be finite and positive";
    if (options.durationSeconds && !positiveFinite(*options.durationSeconds)) return "Duration must be finite and positive";
    if (!QStringList{"none", "mic", "system", "mix"}.contains(options.audio)) return "Unknown audio source";
    if (!QStringList{"mp4", "mov", "avi", "flv"}.contains(options.container)) return "Unknown video container";
    if (QFileInfo(options.output).suffix().compare(options.container, Qt::CaseInsensitive) != 0)
        return "Output extension does not match the container";
    if (options.countdownSeconds != 0 && options.countdownSeconds != 3 && options.countdownSeconds != 5)
        return "Countdown must be 0, 3 or 5 seconds";
    if (const auto error = validateCaptureTarget(options); !error.isEmpty()) return error;
    if (const auto error = validateOutputPath(options.output); !error.isEmpty()) return error;
    const QFileInfo part(partialOutputPath(options.output));
    if (part.exists() || part.isSymLink())
        return "A partial file already exists. Choose a new filename. Retained file: " + part.filePath();
    return {};
}

QString validateCaptureTarget(const RecordingOptions& options) {
    if (options.target == "display") {
        if (options.displayIndex < 0) return "Display index must not be negative";
    } else if (options.target == "window") {
        if (!options.windowId) return "A window identifier is required";
    } else if (options.target == "region") {
        if (options.region.width() <= 0 || options.region.height() <= 0) return "Capture region must not be empty";
    } else return "Unknown capture target";
    return {};
}
}
