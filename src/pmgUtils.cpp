#include "pmgUtils.hpp"

#include "esp_timer.h"

namespace pmg::util::time {

    uint32_t millis() {
        return static_cast<uint32_t>(esp_timer_get_time() / 1000ULL);
    }

    uint64_t micros() {
        return static_cast<uint64_t>(esp_timer_get_time());
    }

}