#pragma once

#include <cstdint>
#include <string>

namespace pmg::util::time {

    uint32_t millis();
    uint64_t micros();

}

namespace pmg::util::string {

    std::string& toLower(std::string& txt);

}