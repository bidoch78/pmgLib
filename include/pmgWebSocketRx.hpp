#pragma once

#include <ArduinoJson.h>
#include <esp_http_server.h>

#include <vector>
#include <variant>
#include <cstdint>
#include <string>

namespace pmg::core {

    /***
     * 
     * IMPLEMENT MAX PAYLOAD SIZE
     */

    class webSocketRx {

        public: 

            enum class dType {
                Undefined,
                Json,
                Text,
                Binary
            };

        private:

            using RxData = std::variant<std::monostate, JsonDocument, std::string, std::vector<uint8_t>>;

            RxData _data = std::monostate{};

        public:

            webSocketRx() = default;
            ~webSocketRx() = default;

            dType getType() const;

            bool readData(httpd_req_t* req);

            const JsonDocument& getJson() const;            
            const std::vector<uint8_t>& getBinary() const;
            const std::string& getText() const;

    };

}