#pragma once

#include <pmgLog.hpp>
#include <pmgWebSocketRx.hpp>
#include <pmgWebSocketTx.hpp>

#include <functional>
#include <string>
#include <cstdint>
#include <map>

namespace pmg::core {

enum class webSocketState : uint8_t {
    CONNECTING = 0,
    OPEN = 1,
    CLOSING = 2,
    CLOSED = 3
};

enum class webSocketMessageStringType : char {
    STRING = 'S',
    JSON = 'J',
    PINGPONG = '@'
};

class webSocket {

    public:

        using MessageCallback   = std::function<void(int)>;
        using CloseCallback     = std::function<void(int, int32_t, const std::string&)>;
        using PongCallBack      = std::function<void(int)>;

        private:

            httpd_handle_t _server = nullptr;
            webSocketRx _rx;
            webSocketTx _tx;

            int _socketfd = -1;
            webSocketState _state = webSocketState::CLOSED;

            uint32_t _listenerId = 0;

            std::map<uint32_t, MessageCallback> _messageCallbacks;
            std::map<uint32_t, CloseCallback> _closeCallbacks;
            std::map<uint32_t, PongCallBack> _pongCallbacks;
            
        public:

            webSocket(httpd_handle_t server, int socketfd);
            ~webSocket();
            
            int32_t getSocketFd() const;
            bool isConnected() const;
            webSocketState getReadyState() const;

            webSocketRx& rx();
            webSocketTx& tx();

            esp_err_t read(httpd_req_t *req, bool dispatch = true);

            esp_err_t sendJson(const JsonDocument& document, const char* prefix = "J:");
            esp_err_t sendText(const char* data, std::size_t size, const char* prefix = "S:");
            esp_err_t sendBinary(const std::uint8_t* data, std::size_t size);

            esp_err_t ping();
            esp_err_t close(uint16_t code = 1000, const std::string& reason = "");

            uint32_t onMessage(MessageCallback callback);
            uint32_t onClose(CloseCallback callback);
            uint32_t onPong(PongCallBack callback);


            void removeMessageListener(uint32_t id);
            void removeCloseListener(uint32_t id);
            void removePongListener(uint32_t id);

            void dispatchMessage();
            void dispatchClose(int32_t code, const std::string& reason);
            void dispatchPong();

    };

}