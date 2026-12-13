#include <ArduinoJson.h>

#include "pmgWebSocketTx.hpp"
#include "pmgUtils.hpp"
#include "pmgLog.hpp"
#include <new>
#include <cstring>
#include <algorithm>
#include <freertos/task.h>

namespace pmg::core {

webSocketTx::webSocketTx(httpd_handle_t server) {

    _ctl.reset(new (std::nothrow) control);

    if (!_ctl) {
        LOG_SYSTEM(Log::MEMORY, "Unable to allocate TX control block");
        return;
    }

    _ctl->mutex = xSemaphoreCreateMutex();

    if (_ctl->mutex == nullptr) {
        LOG_SYSTEM(Log::MEMORY, "Unable to create TX manager mutex");
        _ctl.reset();
        return;
    }

    _ctl->owner = this;
    _mutex = _ctl->mutex;

    if (server == nullptr) {
        LOG_SYSTEM(Log::MEMORY, "Invalid HTTP server handle");
        return;
    }

    _server = server;

}

webSocketTx::~webSocketTx() {

    if (!_ctl) { LOG_SYSTEM(Log::CONSTRnDESTR, "Destructor(webSocketTx:!_ctrl)"); return; }

    // 1) Forbid new work and detach from workers that are queued but not started yet.
    //    They will see owner == nullptr and leave without touching this object.
    {
        const LockGuard lock(_mutex);

        if (lock.locked()) {

            _shuttingDown = true;
            _initialized = false;
            _ctl->owner = nullptr;

            if (_workerScheduled || _queueSize != 0) {
                LOG_SYSTEM(Log::MEMORY, "Destroying TX manager while worker is active: worker=%d, queued=%zu", _workerScheduled, _queueSize);
            }

            const std::size_t busy = static_cast<std::size_t>(
                std::count_if(_buffers.begin(),_buffers.end(), [](const auto& buffer) { return buffer->state != bufferState::Available; })
            );

            if (busy != 0) {
                LOG_SYSTEM(Log::MEMORY, "Destroying TX manager with %zu busy buffer(s)", busy);
            }

        }

    }

    // 2) Wait for a worker that is currently running (it may be inside httpd_ws_send_frame_async).
    //    Freeing the members before it leaves would be a use-after-free, so we never give up.
    //    Must NOT be called from the httpd task itself (it would wait for itself).
    for (std::uint32_t waited = 0; ; ++waited) {

        bool running = false;

        {
            const LockGuard lock(_mutex);
            running = lock.locked() && _ctl->running;
        }

        if (!running) break;

        if (waited != 0 && (waited % 100) == 0) {
            LOG_SYSTEM(Log::MEMORY, "Destroying TX manager: still waiting for running worker");
        }

        vTaskDelay(pdMS_TO_TICKS(10));

    }

    // 3) No worker can reach this object anymore: members are destroyed normally.
    //    The mutex is released by the control block once the last pending callback is gone.
    _mutex = nullptr;

    LOG_SYSTEM(Log::CONSTRnDESTR, "Destructor(webSocketTx)"); 

}

std::size_t webSocketTx::getBufferSize() { return _bufferSize; }

void webSocketTx::initialize(std::size_t bufferSize, std::size_t maxBuffers) {

    if (_initialized) return;
    if (bufferSize == 0 || maxBuffers == 0) return;

    _bufferSize = bufferSize;
    _maxBuffers = maxBuffers;

    _buffers.reserve(maxBuffers);
    _queue.resize(maxBuffers, nullptr);

    //Create a scope for the LockGuard
    //Never see that before ;-)
    {

        const LockGuard lock(_mutex);

        if (!lock.locked()) {
            LOG_SYSTEM(Log::MEMORY, "Unable to lock TX manage");
            return;
        }

        //Initialize the first buffer
        if (createBufferLocked(false) == nullptr) {
            LOG_SYSTEM(Log::MEMORY, "Unable to create initial buffer %zu/%zu", std::size_t{1}, _maxBuffers);
            return;
        }

        _initialized = true;

    }

}

bool webSocketTx::isInitialized() const {
    
    if (_mutex == nullptr) return false;

    const LockGuard lock(_mutex);

    if (!lock.locked()) return false;

    return _initialized && !_shuttingDown;

}

void webSocketTx::beginShutdown() {
    
    if (_mutex == nullptr) return;
    
    const LockGuard lock(_mutex);

    if (!lock.locked()) return;

    _shuttingDown = true;

}

// -----------------------------------------------------------------------------
// acquire a buffer
// -----------------------------------------------------------------------------
webSocketTx::buffer* webSocketTx::acquireBuffer() {

    if (_mutex == nullptr) return nullptr;

    const LockGuard lock(_mutex);

    if (!lock.locked() || !_initialized || _shuttingDown) return nullptr;

    //Check if an existing buffer is usable before to create a new one
    for (auto& buffer : _buffers) {

        if (buffer->state == bufferState::Available) {
            buffer->state = bufferState::Acquired;
            buffer->stateChangedAtUs = util::time::micros();
            buffer->size = 0;
            buffer->fd = -1;
            buffer->frameType = HTTPD_WS_TYPE_TEXT;
            return buffer.get();
        }

    }

    // No buffer available frame is dropped
    if (_buffers.size() >= _maxBuffers) {
        ++_droppedFrames;
        LOG_SYSTEM(Log::MEMORY, "TX pool exhausted: %zu/%zu buffers busy", _buffers.size(), _maxBuffers);
        return nullptr;
    }

    return createBufferLocked(true);

}

// -----------------------------------------------------------------------------
// create a buffer must be used with LockGuard
// -----------------------------------------------------------------------------
webSocketTx::buffer* webSocketTx::createBufferLocked(bool acquired) {

    if (_buffers.size() >= _maxBuffers) return nullptr;

    std::unique_ptr<buffer> nbuffer(new (std::nothrow) buffer(_bufferSize));

    if (!nbuffer) {
        ++_droppedFrames;
        LOG_SYSTEM(Log::MEMORY, "Unable to allocate %zu-byte TX buffer", _bufferSize);
        return nullptr;
    }

    nbuffer->id = _nextBufferId++;

    nbuffer->state = acquired ? bufferState::Acquired : bufferState::Available;

    nbuffer->stateChangedAtUs = pmg::util::time::micros();

    buffer* result = nbuffer.get();

    _buffers.push_back(std::move(nbuffer));
    LOG_SYSTEM(Log::MEMORY, "TX pool grown to %zu/%zu buffers", _buffers.size(), _maxBuffers);

    return result;

}

// -----------------------------------------------------------------------------
// Release a buffer
// -----------------------------------------------------------------------------
void webSocketTx::releaseBuffer(buffer* buffer) {

    if (buffer == nullptr || _mutex == nullptr) return;

    const LockGuard lock(_mutex);

    if (!lock.locked()) return;

    releaseBufferLocked(buffer);

}

// -----------------------------------------------------------------------------
// release a buffer must be used with LockGuard
// -----------------------------------------------------------------------------
void webSocketTx::releaseBufferLocked(buffer* buf) {

    if (buf == nullptr) return;

    const bool findBuff = std::any_of(_buffers.begin(), _buffers.end(),
            [buf](const auto& candidate) { return candidate.get() == buf; }
            );

    if (!findBuff) {
        LOG_SYSTEM(Log::MEMORY, "Attempt to release an unknown buffer");
        return;
    }

    if (buf->state == bufferState::Available) {
        LOG_SYSTEM(Log::MEMORY, "Double release detected buffer %u", buf->id);
        return;
    }

    buf->size = 0;
    buf->fd = -1;
    buf->frameType = HTTPD_WS_TYPE_TEXT;
    buf->state = bufferState::Available;

    buf->stateChangedAtUs = util::time::micros();

}

// -----------------------------------------------------------------------------
// Manage queuing system
// -----------------------------------------------------------------------------

bool webSocketTx::pushQueueLocked(buffer* buf) {
    
    if (buf == nullptr || _queue.empty() || _queueSize >= _queue.size()) return false;

    _queue[_queueTail] = buf;
    _queueTail = (_queueTail + 1) % _queue.size();
    ++_queueSize;

    return true;

}

webSocketTx::buffer* webSocketTx::popQueueLocked() {
    
    if (_queueSize == 0) return nullptr;

    buffer* buf = _queue[_queueHead];

    _queue[_queueHead] = nullptr;
    _queueHead = (_queueHead + 1) % _queue.size();
    --_queueSize;

    return buf;

}

// -----------------------------------------------------------------------------
// Release all queued buffers without sending them (must be used with LockGuard)
// -----------------------------------------------------------------------------

void webSocketTx::drainQueueLocked() {

    while (buffer* buf = popQueueLocked()) {
        releaseBufferLocked(buf);
    }

}

// -----------------------------------------------------------------------------
// Ajout dans la file TX
// -----------------------------------------------------------------------------
esp_err_t webSocketTx::enqueueBuffer(buffer* buf) {

    if (buf == nullptr || _mutex == nullptr || _server == nullptr) return ESP_ERR_INVALID_STATE;
  
    const LockGuard lock(_mutex);

    if (!lock.locked() || !_initialized || _shuttingDown)  return ESP_ERR_INVALID_STATE;

    const bool findBuff = std::any_of(_buffers.begin(), _buffers.end(),
        [buf](const auto& candidate) { return candidate.get() == buf; }
        );
        
    if (!findBuff) return ESP_ERR_INVALID_ARG;

    if (buf->state != bufferState::Acquired) {
        LOG_SYSTEM(Log::MEMORY, "Buffer %u is not acquired", buf->id);
        return ESP_ERR_INVALID_STATE;
    }

    // Check the capacity BEFORE any side effect: the push below can then no longer fail
    // and there is nothing to roll back if httpd_queue_work fails.
    if (_queue.empty() || _queueSize >= _queue.size()) {
        ++_droppedFrames;
        LOG_SYSTEM(Log::MEMORY, "WebSocket TX queue full: %zu/%zu", _queueSize, _queue.size());
        return ESP_ERR_NO_MEM;
    }

    // No worker yet: schedule it first. We hold the mutex, so the callback blocks until
    // this function returns, and finds the buffer already in the queue.
    if (!_workerScheduled) {

        // The worker owns a reference on the control block, it can outlive this object
        auto* context = new (std::nothrow) std::shared_ptr<control>(_ctl);

        if (context == nullptr) {
            ++_failedFrames;
            LOG_SYSTEM(Log::MEMORY, "Unable to allocate TX worker context");
            return ESP_ERR_NO_MEM;
        }

        const esp_err_t result = httpd_queue_work(_server, httpWorkerCallback, context);

        if (result != ESP_OK) {
            delete context;
            ++_failedFrames;
            LOG_SYSTEM(Log::MEMORY, "httpd_queue_work failed: %s", esp_err_to_name(result));
            return result;   // buffer still Acquired, queue untouched
        }

        _workerScheduled = true;
        _workerScheduledAtUs = util::time::micros();

    }

    if (!pushQueueLocked(buf)) {
        // Unreachable (capacity checked above). If it ever happens the worker, if any,
        // simply finds an empty queue and clears _workerScheduled itself.
        ++_failedFrames;
        LOG_SYSTEM(Log::MEMORY, "TX queue push failed for buffer %u", buf->id);
        return ESP_FAIL;
    }

    buf->state = bufferState::Queued;
    buf->stateChangedAtUs = util::time::micros();

    return ESP_OK;

}

// -----------------------------------------------------------------------------
// Callback HTTP used by httpd_queue_work
// -----------------------------------------------------------------------------
void webSocketTx::httpWorkerCallback(void* argument) {
    
    // Takes ownership of the context allocated in enqueueBuffer
    std::unique_ptr<std::shared_ptr<control>> context(static_cast<std::shared_ptr<control>*>(argument));

    if (!context || !*context) return;

    const std::shared_ptr<control>& ctl = *context;

    webSocketTx* manager = nullptr;

    {
        const LockGuard lock(ctl->mutex);

        // Manager destroyed since the work was queued: leave without touching it
        if (!lock.locked() || ctl->owner == nullptr) return;

        manager = ctl->owner;
        ctl->running = true;   // the destructor now waits for us
    }

    manager->processQueue();

    // Last access to the manager: after this the destructor may proceed
    {
        const LockGuard lock(ctl->mutex);
        if (lock.locked()) ctl->running = false;
    }

}

// -----------------------------------------------------------------------------
// Process the buffer in queue
// -----------------------------------------------------------------------------
void webSocketTx::processQueue() {

    while (true) {

        buffer* buf = nullptr;

        {

            const LockGuard lock(_mutex);

            // Only possible with an invalid mutex: nothing else can be done
            if (!lock.locked()) { _workerScheduled = false; return; }

            buf = popQueueLocked();

            //Nothing to send: the flag is reset under the same lock as the pop,
            //so an enqueue can never see a stale "scheduled" state
            if (buf == nullptr) { _workerScheduled = false; return; }

            //Shutting down: drop the frame, keep draining until the queue is empty
            if (_shuttingDown) {
                releaseBufferLocked(buf);
                continue;
            }

            buf->state = bufferState::Sending;
            buf->stateChangedAtUs = util::time::micros();

        }

        // Send without lock _mutex, other sendXXX function need to continue to work normally (adding new one to buffer)
        sendBuffer(buf);

    }

}

// -----------------------------------------------------------------------------
// Send a buffer
// -----------------------------------------------------------------------------
void webSocketTx::sendBuffer(buffer* buf) {

    if (buf == nullptr) return;

    httpd_ws_frame_t frame{};

    frame.type = buf->frameType;
    frame.payload = buf->data.data();
    frame.len = buf->size;
    
    const int fd = buf->fd;

    const esp_err_t result = httpd_ws_send_frame_async(_server, fd, &frame);

    {

        const LockGuard lock(_mutex);

        if (!lock.locked()) return;

        if (result == ESP_OK) { 
            ++_sentFrames; 
        } 
        else {
            ++_failedFrames;
            LOG_SYSTEM(Log::MEMORY, "WebSocket send failed: buffer=%u, fd=%d, error=%s", buf->id, fd, esp_err_to_name(result));
        }

        /* always release buffer even if websocket is closed or something wrong happens */
        releaseBufferLocked(buf);

    }

}

// -----------------------------------------------------------------------------
// Clean all buffers unused (if a buffer is not on the correct status and always allocated for any reason)
// -----------------------------------------------------------------------------
std::size_t webSocketTx::cleanup() {

    if (_mutex == nullptr) return 0;

    const std::uint64_t currentTimeUs = util::time::micros();

    const LockGuard lock(_mutex);

    if (!lock.locked()) return 0;

    // Watchdog: a worker scheduled long ago that never started (httpd stopped, callback lost...)
    // would block the TX forever. Drop what is queued and allow a new schedule.
    if (_workerScheduled && !_ctl->running && (currentTimeUs - _workerScheduledAtUs) > workerTimeoutUs) {
        LOG_SYSTEM(Log::MEMORY, "TX worker lost, resetting: queued=%zu", _queueSize);
        _failedFrames += static_cast<std::uint32_t>(_queueSize);
        drainQueueLocked();
        _workerScheduled = false;
    }

    if (_buffers.size() <= 1) return 0;

    std::size_t removed = 0;
    auto iterator = _buffers.begin();

    while (iterator != _buffers.end() && _buffers.size() > 1) {

        const buffer& buf = **iterator;

        //remove only buffer with state not available and with timeout
        if (buf.state != bufferState::Available) { ++iterator; continue; }
        if ((currentTimeUs - buf.stateChangedAtUs) < idleTimeoutUs) { ++iterator; continue; }

        LOG_SYSTEM(Log::MEMORY, "Removing idle TX buffer %u", buf.id);

        iterator = _buffers.erase(iterator);

        ++removed;
        
    }

    if (removed != 0) {
        LOG_SYSTEM(Log::MEMORY, "Cleanup removed %zu buffer(s), remaining=%zu", removed, _buffers.size());
    }

    return removed;

}

// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
// Sending methods
// -----------------------------------------------------------------------------    
// -----------------------------------------------------------------------------

// -----------------------------------------------------------------------------
// Base method for sending
// -----------------------------------------------------------------------------
esp_err_t webSocketTx::send(int fd, httpd_ws_type_t frameType, const std::uint8_t* data, std::size_t size, const char* prefix) {

    if (fd < 0 || data == nullptr || size == 0) return ESP_ERR_INVALID_ARG;

    const std::size_t prefixSize = prefix != nullptr ? std::strlen(prefix) : 0;

    if (prefixSize > _bufferSize || size > _bufferSize - prefixSize) {
        LOG_SYSTEM(Log::MEMORY, "WebSocket payload too large: %zu + %zu > %zu", size, prefixSize, _bufferSize);
        return ESP_ERR_INVALID_SIZE;
    }

    const std::size_t totalSize = size + prefixSize;

    buffer* nBuffer = acquireBuffer();

    if (nBuffer == nullptr) return ESP_ERR_NO_MEM;

    if (prefixSize > 0) std::memcpy(nBuffer->data.data(), prefix, prefixSize);
    std::memcpy(nBuffer->data.data() + prefixSize, data, size);

    nBuffer->fd = fd;
    nBuffer->frameType = frameType;
    nBuffer->size = totalSize;

    const esp_err_t result = enqueueBuffer(nBuffer);

    if (result != ESP_OK) {
        releaseBuffer(nBuffer);
        return result;
    }

    return ESP_OK;
    
}

// -----------------------------------------------------------------------------
// Send JSON data
// -----------------------------------------------------------------------------

esp_err_t webSocketTx::sendJson(int fd, const JsonDocument& document, const char* prefix) {

    if (fd < 0) return ESP_ERR_INVALID_ARG;

    const std::size_t requiredSize = measureJson(document);
    const std::size_t prefixSize = prefix != nullptr ? std::strlen(prefix) : 0;

    if (requiredSize == 0) return ESP_FAIL;
    
    if (prefixSize > _bufferSize || requiredSize > _bufferSize - prefixSize) {
        LOG_SYSTEM(Log::MEMORY, "WebSocket JSON payload too large: %zu + %zu > %zu", requiredSize, prefixSize, _bufferSize);
        return ESP_ERR_INVALID_SIZE;
    }

    std::string json;
    json.reserve(requiredSize);
    const std::size_t written = serializeJson(document, json);

    if (written != requiredSize) {
        LOG_SYSTEM(Log::MEMORY, "WebSocket JSON error during string conversion");
        return ESP_FAIL;
    }

    return send(fd, HTTPD_WS_TYPE_TEXT, reinterpret_cast<const std::uint8_t*>(json.c_str()), json.length(), prefix);

}

// -----------------------------------------------------------------------------
// Send Text
// -----------------------------------------------------------------------------

esp_err_t webSocketTx::sendText(int fd, const char* data, std::size_t size, const char* prefix) {
    return send(fd, HTTPD_WS_TYPE_TEXT, reinterpret_cast<const std::uint8_t*>(data), size, prefix);
}

// -----------------------------------------------------------------------------
// Send Binary
// -----------------------------------------------------------------------------

esp_err_t webSocketTx::sendBinary(int fd, const std::uint8_t* data, std::size_t size) {
    return send(fd, HTTPD_WS_TYPE_BINARY, data, size, nullptr);
}

}