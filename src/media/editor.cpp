#include "editor.h"
#include <cmath>

namespace wpsrecorder {
QString validateEditRange(double start, double end, double duration) {
    if (!std::isfinite(start) || !std::isfinite(end) || !std::isfinite(duration) ||
        start < 0 || start >= end || end > duration + 0.000001)
        return "Choose a nonempty interval within the source duration";
    return {};
}
}
