#include <pmgWebSocket.hpp>
#include <pmgUtils.hpp>
#include <string>
#include <cstdint>
#include <map>

namespace pmg::core {

    webSocket::webSocket(httpd_handle_t server, int socketfd) : _server(server), _tx(server), _socketfd(socketfd), _state(webSocketState::OPEN) {
        _tx.initialize();
    }

    webSocket::~webSocket() {
        LOG_SYSTEM(Log::CONSTRnDESTR, "Destructor(webSocket)");
    }

    int32_t webSocket::getSocketFd() const { return _socketfd; }

    bool webSocket::isConnected() const { return _state == webSocketState::OPEN; }

    webSocketState webSocket::getReadyState() const { return _state; }

    webSocketRx& webSocket::rx() { return _rx; }
    webSocketTx& webSocket::tx() { return _tx; }

    esp_err_t webSocket::read(httpd_req_t *req, bool dispatch) {

        esp_err_t err = _rx.readData(req);
        if (dispatch) dispatchMessage();
        return err;

    }

    esp_err_t webSocket::ping() {
        LOG_NETWORK(Log::WEBSOCKET_PING, "send ping, socket: %d", _socketfd);
        return _tx.sendText(_socketfd, "ping", 4);
    }

    esp_err_t webSocket::close(uint16_t code, const std::string& reason) {

        if (_state != webSocketState::OPEN || _server == nullptr || _socketfd < 0) return ESP_ERR_INVALID_STATE;

        /*
        * Control Frame 125 octets.
        *
        * CLOSE payload :
        * - 2 octets for the code error
        * - max 123 octets for reason
        */
        constexpr size_t MAX_CLOSE_PAYLOAD = 125;
        constexpr size_t MAX_REASON_LENGTH = 123;

        const size_t reasonLength = std::min(reason.length(), MAX_REASON_LENGTH);

        uint8_t payload[MAX_CLOSE_PAYLOAD];

        // Thx IA ;-)
        payload[0] = static_cast<uint8_t>((code >> 8) & 0xFF);
        payload[1] = static_cast<uint8_t>(code & 0xFF);

        if (reasonLength > 0) memcpy(payload + 2, reason.c_str(), reasonLength);

        httpd_ws_frame_t frame = {};

        frame.type = HTTPD_WS_TYPE_CLOSE;
        frame.payload = payload;
        frame.len = 2 + reasonLength;

        _state = webSocketState::CLOSING;

        /* send the closing frame (apparently it's not really async) */
        esp_err_t err = httpd_ws_send_frame_async(_server, _socketfd, &frame);

        if (err != ESP_OK) {
            _state = webSocketState::OPEN;
            return err;
        }

        /*
        * Closing frame has been sent now we can close the socket
        */
        err = httpd_sess_trigger_close(_server, _socketfd);

        if (err != ESP_OK) return err;

        return ESP_OK;

    }

    uint32_t webSocket::onMessage(MessageCallback callback) {
        uint32_t id = _listenerId++;
        _messageCallbacks.emplace(id, std::move(callback));
        return id;
    }

    uint32_t webSocket::onClose(CloseCallback callback) {
        uint32_t id = _listenerId++;
        _closeCallbacks.emplace(id, std::move(callback));
        return id;
    }

    uint32_t webSocket::onPong(PongCallBack callback) {
        uint32_t id = _listenerId++;
        _pongCallbacks.emplace(id, std::move(callback));
        return id;
    }

    void webSocket::removeMessageListener(uint32_t id) {
        _messageCallbacks.erase(id);
    }

    void webSocket::removeCloseListener(uint32_t id) {
        _closeCallbacks.erase(id);
    }

    void webSocket::removePongListener(uint32_t id) {
        _pongCallbacks.erase(id);
    }

    // /* what happen when a delete is called during dispatch??? */

    void webSocket::dispatchMessage() {

        //First check if it's ping or pong messages
        if (_rx.getType() == webSocketRx::dType::Text) {

            std::string txt = _rx.getText();
            txt = util::string::toLower(txt);
            
            if (txt == "ping") {
                LOG_NETWORK(Log::WEBSOCKET_PING, "receive ping, socket: %d", _socketfd);
                _tx.sendText(_socketfd, "pong", 4);
                return;
            }
            else if (txt == "pong") {
                LOG_NETWORK(Log::WEBSOCKET_PING, "receive pong, socket: %d", _socketfd);
                dispatchPong();
                return;
            }

        }
        else if (_rx.getType() == webSocketRx::dType::Json) {

            const JsonDocument& doc = _rx.getJson();

            std::string type = doc["type"] | "";
            util::string::toLower(type);

            if (type == "ping") {
                LOG_NETWORK(Log::WEBSOCKET_PING, "receive ping, socket: %d", _socketfd);
                std::string json = R"({"type":"pong"})";
                _tx.sendText(_socketfd, json.c_str(), json.length(), "J:");
                return;
            }
            else if (type == "pong") {
                LOG_NETWORK(Log::WEBSOCKET_PING, "receive pong, socket: %d", _socketfd);
                dispatchPong();
                return;
            }

        }

        /////////////////////////////////

        auto it = _messageCallbacks.begin();
        while (it != _messageCallbacks.end()) {
            auto current = it++;
            current->second(_socketfd);
        }

    }

    void webSocket::dispatchPong() {
        auto it = _pongCallbacks.begin();
        while (it != _pongCallbacks.end()) {
            auto current = it++;
            current->second(_socketfd);
        }
    }

    void webSocket::dispatchClose(int32_t code, const std::string& reason) {

        auto it = _closeCallbacks.begin();
        while (it != _closeCallbacks.end()) {
            auto current = it++;
            current->second(_socketfd, code, reason);
        }

        _socketfd = -1;
        _server = nullptr;
        _state = webSocketState::CLOSED;

    }

    esp_err_t webSocket::sendJson(const JsonDocument& document, const char* prefix) {
        if (_socketfd > 0) return _tx.sendJson(_socketfd, document, prefix);
        return ESP_FAIL;
    }

    esp_err_t webSocket::sendText(const char* data, std::size_t size, const char* prefix) {
        if (_socketfd > 0) return _tx.sendText(_socketfd, data, size, prefix);
        return ESP_FAIL;
    }

    esp_err_t webSocket::sendBinary(const std::uint8_t* data, std::size_t size) {
        if (_socketfd > 0) return _tx.sendBinary(_socketfd, data, size);
        return ESP_FAIL;
    }

}