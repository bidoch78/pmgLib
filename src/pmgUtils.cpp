#include "pmgUtils.hpp"
#include <algorithm>
#include "esp_timer.h"

namespace pmg::util::time {

    uint32_t millis() {
        return static_cast<uint32_t>(esp_timer_get_time() / 1000ULL);
    }

    uint64_t micros() {
        return static_cast<uint64_t>(esp_timer_get_time());
    }

}

namespace pmg::util::string {

    std::string& toLower(std::string& txt) {

        std::transform(txt.begin(), txt.end(), txt.begin(), [](unsigned char c) { return std::tolower(c); });
        return txt;

    }

}