#pragma once

#include <ArduinoJson.h>
#include <esp_http_server.h>
#include <pmgLockGuard.hpp>
#include <cstdint>
#include <vector>
#include <memory>

namespace pmg::core {

/* 
    YBI 08/12/2026

    This class operates using an asynchronous data-sending mode.
    This means that when we send data to the socket, it is stored in a buffer, placed in a queue, and subsequently transmitted via the `httpd_queue_work` method.
    The challenge lies in managing concurrent access.

    Claude helps me a lot to build a really good code here!! Specially for managing the different status and deadlock (via mutex)

*/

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
                uint64_t stateChangedAtUs = 0;
                uint32_t id = 0;
                buffer(const size_t bufferSize) : data(bufferSize) {  }
            };

            [[nodiscard]]
            esp_err_t send(int fd, httpd_ws_type_t frameType, const std::uint8_t* data, std::size_t size, const char* prefix);

            [[nodiscard]]
            buffer* acquireBuffer();
            void releaseBuffer(buffer* buffer);

            [[nodiscard]]
            buffer* createBufferLocked(bool acquired);
            void releaseBufferLocked(buffer* buffer);

            [[nodiscard]]
            esp_err_t enqueueBuffer(buffer* buffer);

            [[nodiscard]]
            bool pushQueueLocked(buffer* buffer);

            [[nodiscard]]
            buffer* popQueueLocked();

            /* release every queued buffer without sending it (shutdown / watchdog) */
            void drainQueueLocked();

            /*
                Control block shared between the manager and every pending httpd worker.
                It outlives the manager: a worker queued with httpd_queue_work can never be cancelled,
                so it must be able to detect (owner == nullptr) that the manager is gone.
                The mutex lives here so it is never deleted while a worker may still use it.
            */
            struct control {
                SemaphoreHandle_t mutex = nullptr;
                webSocketTx* owner = nullptr;   // protected by mutex
                bool running = false;           // worker currently uses owner, protected by mutex
                ~control() { if (mutex != nullptr) vSemaphoreDelete(mutex); }
            };

            static void httpWorkerCallback(void* argument);
            void processQueue();

            void sendBuffer(buffer* buffer);

            httpd_handle_t _server = nullptr;

            std::shared_ptr<control> _ctl;

            /* copy of _ctl->mutex (valid as long as the manager lives) */
            mutable SemaphoreHandle_t _mutex = nullptr;

            /* buffers => here unique_ptr ensure the pointers never changed */
            std::vector<std::unique_ptr<buffer>> _buffers;

            std::size_t _bufferSize = 0;
            std::size_t _maxBuffers = 0;

            bool _workerScheduled = false;
            std::uint64_t _workerScheduledAtUs = 0;
            bool _shuttingDown = false;
            bool _initialized = false;

            uint32_t _nextBufferId = 1;

            uint32_t _sentFrames = 0;
            uint32_t _droppedFrames = 0;
            uint32_t _failedFrames = 0;

            /* order of buffer to send */
            std::vector<buffer*> _queue;
            std::size_t _queueHead = 0;
            std::size_t _queueTail = 0;
            std::size_t _queueSize = 0;

        public:

            inline static std::size_t defaultBufferSize = 4096;
            inline static std::size_t defaultMaxBuffers = 10;
            
            static constexpr std::uint64_t idleTimeoutUs = 15ULL * 1000ULL * 1000ULL; // 15 seconds

            /* a worker scheduled for longer than this without running is considered lost (see cleanup) */
            static constexpr std::uint64_t workerTimeoutUs = 4ULL * 1000ULL * 1000ULL; // 4 seconds

            webSocketTx(httpd_handle_t server);
            ~webSocketTx();
            
            void initialize(std::size_t bufferSize = defaultBufferSize, std::size_t maxBuffers = defaultMaxBuffers);

            //Remove assignment operator & copy constructor
            webSocketTx(const webSocketTx&) = delete;
            webSocketTx& operator=(const webSocketTx&) = delete;
            webSocketTx(webSocketTx&&) = delete;
            webSocketTx& operator=(webSocketTx&&) = delete;

            bool isInitialized() const;

            esp_err_t sendJson(int fd, const JsonDocument& document, const char* prefix = "J:");
            esp_err_t sendText(int fd, const char* data, std::size_t size, const char* prefix = "S:");
            esp_err_t sendBinary(int fd, const std::uint8_t* data, std::size_t size);

            /* dstroy all unused buffers (based on idletimeout) */
            std::size_t cleanup();

            /* stop to get new queries (probably never use it but....) */
            void beginShutdown();

            std::size_t getBufferSize();

    };

}