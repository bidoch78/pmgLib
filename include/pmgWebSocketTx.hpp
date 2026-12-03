#pragma once

#include <ArduinoJson.h>
#include <esp_http_server.h>
#include <pmgLockGuard.hpp>
#include <cstdint>
#include <vector>
#include <memory>

namespace pmg::core {

    class webSocketTx {

        private:

            //State of the buffer
            enum class bufferState : std::uint8_t {
                Available, // not used
                Acquired, // buffer acquisition in progress
                Queued, // put in queue
                Sending // sending in progress
            };

            //Buffer data
            struct buffer {
                std::vector<std::uint8_t> data;
                std::size_t size = 0;
                int fd = -1;
                httpd_ws_type_t frameType = HTTPD_WS_TYPE_TEXT;
                bufferState state = bufferState::Available;
                uint32_t stateChangedAtUs = 0;
                uint32_t id = 0;
                buffer(const size_t bufferSize) : data(bufferSize) {  }
            };

    //     [[nodiscard]]
    //     esp_err_t send(
    //         int fd,
    //         httpd_ws_type_t frameType,
    //         const std::uint8_t* data,
    //         std::size_t size
    //     );

    //     [[nodiscard]]
    //     Buffer* acquireBuffer();

    //     void releaseBuffer(
    //         Buffer* buffer
    //     );

    //     /*
    //      * Ces méthodes nécessitent que _mutex soit déjà verrouillé.
    //      */
    //     [[nodiscard]]
    //     Buffer* createBufferLocked(
    //         bool acquired
    //     );

    //     void releaseBufferLocked(
    //         Buffer* buffer
    //     );

    //     [[nodiscard]]
    //     bool ownsBufferLocked(
    //         const Buffer* buffer
    //     ) const;

    //     [[nodiscard]]
    //     esp_err_t enqueueBuffer(
    //         Buffer* buffer
    //     );

    //     [[nodiscard]]
    //     bool pushQueueLocked(
    //         Buffer* buffer
    //     );

    //     [[nodiscard]]
    //     Buffer* popQueueLocked();

    //     [[nodiscard]]
    //     bool rollbackLastPushLocked(
    //         Buffer* expected
    //     );

    //     static void httpWorkerCallback(
    //         void* argument
    //     );

    //     void processQueue();

    //     void sendBuffer(
    //         Buffer* buffer
    //     );

    //     [[nodiscard]]
    //     static std::uint64_t nowUs();

            httpd_handle_t _server = nullptr;

            mutable SemaphoreHandle_t _mutex = nullptr;

            /* buffers => here unique_ptr ensure the pointers never changed */
            std::vector<std::unique_ptr<buffer>> _buffers;

            /* order of buffer to send */
            std::vector<buffer*> _queue;

            uint32_t _bufferSize = 0;

    //     std::size_t _queueHead = 0;
    //     std::size_t _queueTail = 0;
    //     std::size_t _queueSize = 0;
    //     std::size_t _maxQueueDepth = 0;

            bool _workerScheduled = false;
            bool _shuttingDown = false;
            bool _initialized = false;

            uint32_t _nextBufferId = 1;

            uint32_t _sentFrames = 0;
            uint32_t _droppedFrames = 0;
            uint32_t _failedFrames = 0;

        public:

    //     static constexpr std::uint64_t idleTimeoutUs = 60ULL * 1000ULL * 1000ULL;

    //     struct Statistics {
    //         std::size_t allocated = 0;
    //         std::size_t available = 0;
    //         std::size_t acquired = 0;
    //         std::size_t queued = 0;
    //         std::size_t sending = 0;

    //         std::size_t queueSize = 0;
    //         std::size_t maxQueueDepth = 0;

    //         bool workerScheduled = false;

    //         std::uint64_t sentFrames = 0;
    //         std::uint64_t droppedFrames = 0;
    //         std::uint64_t failedFrames = 0;
    //     };

            explicit webSocketTx(httpd_handle_t server, uint32_t bufferSize = 4096, uint32_t maxBuffers = 10);
            ~webSocketTx();
            
            //Remove assignment operator & copy constructor
            webSocketTx(const webSocketTx&) = delete;
            webSocketTx& operator=(const webSocketTx&) = delete;
            webSocketTx(webSocketTx&&) = delete;
            webSocketTx& operator=(webSocketTx&&) = delete;

            bool isInitialized() const;

            //esp_err_t sendJson(int fd, const JsonDocument& document);
            //esp_err_t sendText(int fd, const char* data, std::size_t size);
            //esp_err_t sendBinary(int fd, const std::uint8_t* data, std::size_t size);

            /* dstroy all unused buffers (based on idletimeout) */
            //std::size_t cleanup();

            /* stop to get new queries (probably never use it but....) */
            //void beginShutdown();

    //     Statistics statistics() const;

    //     /*
    //      * Refuse les nouveaux envois.
    //      *
    //      * Après cet appel, le propriétaire doit arrêter le serveur HTTP
    //      * avant de détruire le manager.
    //      */

    };

}