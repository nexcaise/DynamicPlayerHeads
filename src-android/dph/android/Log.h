#pragma once

#include "minsa/api/io/Logger.h"

namespace dph::android {

/// Logger of the Android adapter (logcat tag "DynamicPlayerHeads").
inline minsa::io::Logger& log() {
    static minsa::io::Logger logger{"DynamicPlayerHeads"};
    return logger;
}

} // namespace dph::android
