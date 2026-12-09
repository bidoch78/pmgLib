#include "pmgWebSocketRx.hpp"
#include "pmgLog.hpp"

namespace pmg::core {
   
    webSocketRx::~webSocketRx() {
        LOG_NETWORK(Log::CONSTRnDESTR, "Destructor(webSocketRx)");
    }

    webSocketRx::dType webSocketRx::getType() const {

        if (std::holds_alternative<JsonDocument>(_data))
            return dType::Json;

        if (std::holds_alternative<std::string>(_data))
            return dType::Text;

        if (std::holds_alternative<std::vector<uint8_t>>(_data))
            return dType::Binary;

        return dType::Undefined;
    }

    esp_err_t webSocketRx::readData(httpd_req_t* req) {

        //Remove previous data
        _data = std::monostate{};
        
        if (req == nullptr) return ESP_FAIL;
        
        httpd_ws_frame_t frame = {};

        //get the size of the fram
        esp_err_t err = httpd_ws_recv_frame(req, &frame, 0);

        if (err != ESP_OK) return err;
        if (frame.len > maxPayloadSize) return ESP_OK;

        // allocate buffer for payload
        std::vector<uint8_t> buffer(frame.len);

        frame.payload = buffer.data();

        // get Payload
        err = httpd_ws_recv_frame(req, &frame, frame.len);

        if (err != ESP_OK) return err;
        
        // Binary data
        if (frame.type == HTTPD_WS_TYPE_BINARY) {

            _data.emplace<std::vector<uint8_t>>(buffer.begin(), buffer.end());
            return ESP_OK;

        }

        if (frame.type != HTTPD_WS_TYPE_TEXT) return ESP_OK;
        
        // Is it JSON
        if (frame.len >= 2 && buffer[0] == 'J' && buffer[1] == ':') {

            // Build jsonDoc
            auto& json = _data.emplace<JsonDocument>();

            DeserializationError jsonError = deserializeJson(json, buffer.data() + 2, frame.len);
            //json error
            if (jsonError) _data = std::monostate{};
            return ESP_OK;

        }

        if (frame.len >= 2 && buffer[0] == 'S' && buffer[1] == ':') {

            _data.emplace<std::string>(reinterpret_cast<const char*>(buffer.data() + 2), frame.len - 2);
            return ESP_OK;

        }        

        //Finally it's text
        _data.emplace<std::string>(reinterpret_cast<const char*>(buffer.data()), frame.len);
        return ESP_OK;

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