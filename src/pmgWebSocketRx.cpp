#include "pmgWebSocketRx.hpp"
//#include <string>

namespace pmg::core {
    
    webSocketRx::dType webSocketRx::getType() const {

        if (std::holds_alternative<JsonDocument>(_data))
            return dType::Json;

        if (std::holds_alternative<std::string>(_data))
            return dType::Text;

        if (std::holds_alternative<std::vector<uint8_t>>(_data))
            return dType::Binary;

        return dType::Undefined;
    }

    bool webSocketRx::readData(httpd_req_t* req) {

        //Remove previous data
        _data = std::monostate{};
        
        if (req == nullptr) return false;
        
        httpd_ws_frame_t frame = {};

        //get the size of the fram
        esp_err_t err = httpd_ws_recv_frame(req, &frame, 0);

        if (err != ESP_OK || frame.len == 0) return false;
        
        // For now, just read json
        if (frame.type != HTTPD_WS_TYPE_TEXT) return false;
        
        // allocate buffer for payload
        std::vector<uint8_t> buffer(frame.len);

        frame.payload = buffer.data();

        // get Payload
        err = httpd_ws_recv_frame(req, &frame, frame.len);

        if (err != ESP_OK) return false;
        
        // Build jsonDoc
        auto& json = _data.emplace<JsonDocument>();

        DeserializationError jsonError = deserializeJson(json, buffer.data(), frame.len);
        if (jsonError) {
            //json error
            _data = std::monostate{};
            return false;
        }

        return true;

    }

    const JsonDocument& webSocketRx::getJson() const {
        
        if (const auto* json = std::get_if<JsonDocument>(&_data)) return *json;
        static const JsonDocument emptyJson;
        return emptyJson;

    }
    
    const std::vector<uint8_t>& webSocketRx::getBinary() const {
        
        if (const auto* binary = std::get_if<std::vector<uint8_t>>(&_data)) return *binary;
        static const std::vector<uint8_t> emptyBinary;
        return emptyBinary;

    }
        
    const std::string& webSocketRx::getText() const {
        
        if (const auto* text = std::get_if<std::string>(&_data)) return *text;
        static const std::string emptyText;
        return emptyText;

    }

}