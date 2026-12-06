#include <ArduinoJson.h>

#include "pmgWebSocketTx.hpp"
#include "pmgUtils.hpp"
#include <new>

namespace pmg::core {

    webSocketTx::webSocketTx() {

        _mutex = xSemaphoreCreateMutex();

        if (_mutex == nullptr) {
//         ESP_LOGE(
//             TAG,
//             "Unable to create TX manager mutex"
//         );
            return;
        }
   
        //Create a scope for the LockGuard
        //Never see this syntax before ;-)
        {

            const LockGuard lock(_mutex);

            if (!lock.locked()) {
//             ESP_LOGE(
//                 TAG,
//                 "Unable to lock TX manager"
//             );
                return;
            }

            //Initialize the first buffer
            if (createBufferLocked(false) == nullptr) {
//                 ESP_LOGE(
//                     TAG,
//                     "Unable to create initial "
//                     "buffer %zu/%zu",
//                     i + 1,
//                     minBuffers
//                 );
                return;
            }

            _initialized = true;

        }

//     ESP_LOGI(
//         TAG,
//         "Initialized: buffers=%zu, "
//         "bufferSize=%zu, maxBuffers=%zu",
//         _buffers.size(),
//         bufferSize,
//         maxBuffers
//     );

    }

    webSocketTx::~webSocketTx() {

        if (_mutex == nullptr) { return; }

//     {
//         const LockGuard lock(_mutex);

//         if (lock.locked()) {
//             _shuttingDown = true;
//             _initialized = false;

//             if (
//                 _workerScheduled ||
//                 _queueSize != 0
//             ) {
//                 ESP_LOGE(
//                     TAG,
//                     "Destroying TX manager while "
//                     "worker is active: "
//                     "worker=%d, queued=%zu",
//                     _workerScheduled,
//                     _queueSize
//                 );
//             }

//             const std::size_t busy =
//                 static_cast<std::size_t>(
//                     std::count_if(
//                         _buffers.begin(),
//                         _buffers.end(),
//                         const auto& buffer {
//                             return buffer->state !=
//                                 BufferState::Available;
//                         }
//                     )
//                 );

//             if (busy != 0) {
//                 ESP_LOGE(
//                     TAG,
//                     "Destroying TX manager with "
//                     "%zu busy buffer(s)",
//                     busy
//                 );
//             }

//             _buffers.clear();
//         }
//     }

//     vSemaphoreDelete(_mutex);
//     _mutex = nullptr;

    }

    void webSocketTx::initialize(uint32_t bufferSize, uint32_t maxBuffers) {

        _buffers.reserve(maxBuffers);
        _queue.resize(maxBuffers, nullptr);

        //Create a scope for the LockGuard
        //Never see that before ;-)
        {

            const LockGuard lock(_mutex);

            if (!lock.locked()) {
//             ESP_LOGE(
//                 TAG,
//                 "Unable to lock TX manager"
//             );
                return;
            }

            //Initialize the first buffer

//             if (
//                 createBufferLocked(false) ==
//                 nullptr
//             ) {
//                 ESP_LOGE(
//                     TAG,
//                     "Unable to create initial "
//                     "buffer %zu/%zu",
//                     i + 1,
//                     minBuffers
//                 );

//                 return;
//             }

            _initialized = true;

        }

    }

    void webSocketTx::attach(httpd_handle_t server) {

        if (server == nullptr) {
//         ESP_LOGE(
//             TAG,
//             "Invalid HTTP server handle"
//         );
            return;
        }

        _server = server;
    }

    bool webSocketTx::isInitialized() const {
        
        if (_mutex == nullptr) return false;

        const LockGuard lock(_mutex);

        if (!lock.locked()) return false;

        return _initialized && !_shuttingDown;

    }

// void WebSocketTxManager::beginShutdown()
// {
//     if (_mutex == nullptr) {
//         return;
//     }

//     const LockGuard lock(_mutex);

//     if (!lock.locked()) {
//         return;
//     }

//     _shuttingDown = true;
// }

// // -----------------------------------------------------------------------------
// // Envoi JSON
// // -----------------------------------------------------------------------------

// esp_err_t WebSocketTxManager::sendJson(
//     int fd,
//     const JsonDocument& document
// )
// {
//     if (fd < 0) {
//         return ESP_ERR_INVALID_ARG;
//     }

//     const std::size_t requiredSize =
//         measureJson(document);

//     if (requiredSize == 0) {
//         return ESP_FAIL;
//     }

//     if (requiredSize > bufferSize) {
//         ESP_LOGW(
//             TAG,
//             "JSON payload too large: "
//             "%zu > %zu",
//             requiredSize,
//             bufferSize
//         );

//         return ESP_ERR_INVALID_SIZE;
//     }

//     Buffer* buffer = acquireBuffer();

//     if (buffer == nullptr) {
//         return ESP_ERR_NO_MEM;
//     }

//     buffer->fd = fd;
//     buffer->frameType =
//         HTTPD_WS_TYPE_TEXT;

//     const std::size_t written =
//         serializeJson(
//             document,
//             reinterpret_cast<char*>(
//                 buffer->data.data()
//             ),
//             buffer->data.size()
//         );

//     if (written != requiredSize) {
//         ESP_LOGE(
//             TAG,
//             "JSON serialization mismatch: "
//             "expected=%zu, written=%zu",
//             requiredSize,
//             written
//         );

//         releaseBuffer(buffer);

//         return ESP_FAIL;
//     }

//     buffer->size = written;

//     const esp_err_t result =
//         enqueueBuffer(buffer);

//     if (result != ESP_OK) {
//         /*
//          * enqueueBuffer() remet le buffer dans l'état Acquired
//          * lorsqu'un rollback est nécessaire.
//          */
//         releaseBuffer(buffer);

//         return result;
//     }

//     /*
//      * La file TX possède maintenant le buffer.
//      */
//     return ESP_OK;
// }

// // -----------------------------------------------------------------------------
// // Envoi texte
// // -----------------------------------------------------------------------------

// esp_err_t WebSocketTxManager::sendText(
//     int fd,
//     const char* data,
//     std::size_t size
// )
// {
//     return send(
//         fd,
//         HTTPD_WS_TYPE_TEXT,
//         reinterpret_cast<
//             const std::uint8_t*
//         >(data),
//         size
//     );
// }

// // -----------------------------------------------------------------------------
// // Envoi binaire
// // -----------------------------------------------------------------------------

// esp_err_t WebSocketTxManager::sendBinary(
//     int fd,
//     const std::uint8_t* data,
//     std::size_t size
// )
// {
//     return send(
//         fd,
//         HTTPD_WS_TYPE_BINARY,
//         data,
//         size
//     );
// }

// // -----------------------------------------------------------------------------
// // Envoi générique
// // -----------------------------------------------------------------------------

// esp_err_t WebSocketTxManager::send(
//     int fd,
//     httpd_ws_type_t frameType,
//     const std::uint8_t* data,
//     std::size_t size
// )
// {
//     if (
//         fd < 0 ||
//         data == nullptr ||
//         size == 0
//     ) {
//         return ESP_ERR_INVALID_ARG;
//     }

//     if (size > bufferSize) {
//         ESP_LOGW(
//             TAG,
//             "WebSocket payload too large: "
//             "%zu > %zu",
//             size,
//             bufferSize
//         );

//         return ESP_ERR_INVALID_SIZE;
//     }

//     Buffer* buffer = acquireBuffer();

//     if (buffer == nullptr) {
//         return ESP_ERR_NO_MEM;
//     }

//     std::memcpy(
//         buffer->data.data(),
//         data,
//         size
//     );

//     buffer->fd = fd;
//     buffer->frameType = frameType;
//     buffer->size = size;

//     const esp_err_t result =
//         enqueueBuffer(buffer);

//     if (result != ESP_OK) {
//         releaseBuffer(buffer);
//         return result;
//     }

//     return ESP_OK;
// }

// // -----------------------------------------------------------------------------
// // Acquisition d'un buffer
// // -----------------------------------------------------------------------------

// WebSocketTxManager::Buffer*
// WebSocketTxManager::acquireBuffer()
// {
//     if (_mutex == nullptr) {
//         return nullptr;
//     }

//     const LockGuard lock(_mutex);

//     if (
//         !lock.locked() ||
//         !_initialized ||
//         _shuttingDown
//     ) {
//         return nullptr;
//     }

//     /*
//      * Réutilisation prioritaire d'un buffer existant.
//      */
//     for (auto& buffer : _buffers) {
//         if (
//             buffer->state ==
//             BufferState::Available
//         ) {
//             buffer->state =
//                 BufferState::Acquired;

//             buffer->stateChangedAtUs =
//                 nowUs();

//             buffer->size = 0;
//             buffer->fd = -1;
//             buffer->frameType =
//                 HTTPD_WS_TYPE_TEXT;

//             return buffer.get();
//         }
//     }

//     /*
//      * Aucun buffer disponible.
//      * Le pool peut croître dynamiquement jusqu'à maxBuffers.
//      */
//     if (_buffers.size() >= maxBuffers) {
//         ++_droppedFrames;

//         ESP_LOGW(
//             TAG,
//             "TX pool exhausted: "
//             "%zu/%zu buffers busy",
//             _buffers.size(),
//             maxBuffers
//         );

//         return nullptr;
//     }

//     return createBufferLocked(true);
// }

// -----------------------------------------------------------------------------
// Create buffer
// -----------------------------------------------------------------------------
webSocketTx::buffer* webSocketTx::createBufferLocked(bool acquired) {

    if (_buffers.size() >= _buffers.size()) return nullptr;

   // std::unique_ptr<buffer> buf new (std::nothrow) {buffer(_bufferSize)};

    std::unique_ptr<buffer> buf = nullptr;

    if (!buf) {
        
        ++_droppedFrames;

//         ESP_LOGE(
//             TAG,
//             "Unable to allocate "
//             "%zu-byte TX buffer",
//             bufferSize
//         );

//         return nullptr;

    }

    buf->id = _nextBufferId++;

    buf->state = acquired ? bufferState::Acquired : bufferState::Available;

    buf->stateChangedAt = pmg::util::time::millis();

    buffer* result = buf.get();

    _buffers.push_back(std::move(buf));

//     ESP_LOGI(
//         TAG,
//         "TX pool grown to "
//         "%zu/%zu buffers",
//         _buffers.size(),
//         maxBuffers
//     );

    return result;

}

// // -----------------------------------------------------------------------------
// // Libération d'un buffer
// // -----------------------------------------------------------------------------

// void WebSocketTxManager::releaseBuffer(
//     Buffer* buffer
// )
// {
//     if (
//         buffer == nullptr ||
//         _mutex == nullptr
//     ) {
//         return;
//     }

//     const LockGuard lock(_mutex);

//     if (!lock.locked()) {
//         return;
//     }

//     releaseBufferLocked(buffer);
// }

// void WebSocketTxManager::releaseBufferLocked(
//     Buffer* buffer
// )
// {
//     if (buffer == nullptr) {
//         return;
//     }

//     if (!ownsBufferLocked(buffer)) {
//         ESP_LOGE(
//             TAG,
//             "Attempt to release an "
//             "unknown buffer"
//         );

//         return;
//     }

//     if (
//         buffer->state ==
//         BufferState::Available
//     ) {
//         ESP_LOGE(
//             TAG,
//             "Double release detected "
//             "for buffer %u",
//             buffer->id
//         );

//         return;
//     }

//     buffer->size = 0;
//     buffer->fd = -1;
//     buffer->frameType =
//         HTTPD_WS_TYPE_TEXT;

//     buffer->state =
//         BufferState::Available;

//     buffer->stateChangedAtUs =
//         nowUs();
// }

// bool WebSocketTxManager::ownsBufferLocked(
//     const Buffer* buffer
// ) const
// {
//     return std::any_of(
//         _buffers.begin(),
//         _buffers.end(),
//         const auto& candidate {
//             return candidate.get() == buffer;
//         }
//     );
// }

// // -----------------------------------------------------------------------------
// // File circulaire
// // -----------------------------------------------------------------------------

// bool WebSocketTxManager::pushQueueLocked(
//     Buffer* buffer
// )
// {
//     if (
//         buffer == nullptr ||
//         _queueSize >= queueCapacity
//     ) {
//         return false;
//     }

//     _queue[_queueTail] = buffer;

//     _queueTail =
//         (_queueTail + 1) %
//         queueCapacity;

//     ++_queueSize;

//     if (_queueSize > _maxQueueDepth) {
//         _maxQueueDepth = _queueSize;
//     }

//     return true;
// }

// WebSocketTxManager::Buffer*
// WebSocketTxManager::popQueueLocked()
// {
//     if (_queueSize == 0) {
//         return nullptr;
//     }

//     Buffer* buffer =
//         _queue[_queueHead];

//     _queue[_queueHead] = nullptr;

//     _queueHead =
//         (_queueHead + 1) %
//         queueCapacity;

//     --_queueSize;

//     return buffer;
// }

// // -----------------------------------------------------------------------------
// // Rollback d'un ajout dans la file
// // -----------------------------------------------------------------------------

// bool WebSocketTxManager::rollbackLastPushLocked(
//     Buffer* expected
// )
// {
//     if (
//         _queueSize == 0 ||
//         expected == nullptr
//     ) {
//         return false;
//     }

//     const std::size_t lastIndex =
//         (
//             _queueTail +
//             queueCapacity -
//             1
//         ) % queueCapacity;

//     if (_queue[lastIndex] != expected) {
//         ESP_LOGE(
//             TAG,
//             "Unable to rollback TX queue: "
//             "unexpected buffer"
//         );

//         return false;
//     }

//     _queue[lastIndex] = nullptr;
//     _queueTail = lastIndex;

//     --_queueSize;

//     return true;
// }

// // -----------------------------------------------------------------------------
// // Ajout dans la file TX
// // -----------------------------------------------------------------------------

// esp_err_t WebSocketTxManager::enqueueBuffer(
//     Buffer* buffer
// )
// {
//     if (
//         buffer == nullptr ||
//         _mutex == nullptr ||
//         _server == nullptr
//     ) {
//         return ESP_ERR_INVALID_STATE;
//     }

//     const LockGuard lock(_mutex);

//     if (
//         !lock.locked() ||
//         !_initialized ||
//         _shuttingDown
//     ) {
//         return ESP_ERR_INVALID_STATE;
//     }

//     if (!ownsBufferLocked(buffer)) {
//         return ESP_ERR_INVALID_ARG;
//     }

//     if (
//         buffer->state !=
//         BufferState::Acquired
//     ) {
//         ESP_LOGE(
//             TAG,
//             "Buffer %u is not acquired",
//             buffer->id
//         );

//         return ESP_ERR_INVALID_STATE;
//     }

//     if (!pushQueueLocked(buffer)) {
//         ++_droppedFrames;

//         ESP_LOGW(
//             TAG,
//             "WebSocket TX queue full: "
//             "%zu/%zu",
//             _queueSize,
//             queueCapacity
//         );

//         return ESP_ERR_NO_MEM;
//     }

//     buffer->state =
//         BufferState::Queued;

//     buffer->stateChangedAtUs =
//         nowUs();

//     /*
//      * Un worker existe déjà.
//      * Il récupérera aussi ce nouveau message.
//      */
//     if (_workerScheduled) {
//         return ESP_OK;
//     }

//     /*
//      * On marque le worker actif avant l'appel.
//      *
//      * Le mutex reste verrouillé pendant httpd_queue_work().
//      * Un éventuel callback attendra simplement la libération du mutex.
//      */
//     _workerScheduled = true;

//     const esp_err_t result =
//         httpd_queue_work(
//             _server,
//             httpWorkerCallback,
//             this
//         );

//     if (result == ESP_OK) {
//         return ESP_OK;
//     }

//     /*
//      * La programmation du worker a échoué.
//      * Le callback ne possède donc pas encore le buffer.
//      */
//     _workerScheduled = false;

//     const bool rollbackSucceeded =
//         rollbackLastPushLocked(buffer);

//     if (!rollbackSucceeded) {
//         /*
//          * Ce cas ne devrait pas arriver puisque le mutex empêche
//          * les modifications concurrentes de la file.
//          */
//         ESP_LOGE(
//             TAG,
//             "TX queue rollback failed "
//             "for buffer %u",
//             buffer->id
//         );

//         ++_failedFrames;

//         return ESP_FAIL;
//     }

//     /*
//      * La propriété revient à sendJson()/sendText()/sendBinary(),
//      * qui appellera releaseBuffer().
//      */
//     buffer->state =
//         BufferState::Acquired;

//     buffer->stateChangedAtUs =
//         nowUs();

//     ++_failedFrames;

//     ESP_LOGE(
//         TAG,
//         "httpd_queue_work failed: %s",
//         esp_err_to_name(result)
//     );

//     return result;
// }

// // -----------------------------------------------------------------------------
// // Callback HTTP
// // -----------------------------------------------------------------------------

// void WebSocketTxManager::httpWorkerCallback(
//     void* argument
// )
// {
//     auto* manager =
//         static_cast<
//             WebSocketTxManager*
//         >(argument);

//     if (manager == nullptr) {
//         return;
//     }

//     manager->processQueue();
// }

// // -----------------------------------------------------------------------------
// // Traitement de la file
// // -----------------------------------------------------------------------------

// void WebSocketTxManager::processQueue()
// {
//     while (true) {
//         Buffer* buffer = nullptr;

//         {
//             const LockGuard lock(_mutex);

//             if (!lock.locked()) {
//                 return;
//             }

//             buffer = popQueueLocked();

//             if (buffer == nullptr) {
//                 /*
//                  * Cette transition utilise le même mutex que
//                  * enqueueBuffer().
//                  *
//                  * Un producteur qui arrive ensuite verra false
//                  * et programmera un nouveau worker.
//                  */
//                 _workerScheduled = false;
//                 return;
//             }

//             buffer->state =
//                 BufferState::Sending;

//             buffer->stateChangedAtUs =
//                 nowUs();
//         }

//         /*
//          * L'envoi est effectué sans verrouiller _mutex.
//          * Les autres producteurs peuvent donc continuer à ajouter
//          * des messages dans la file.
//          */
//         sendBuffer(buffer);
//     }
// }

// // -----------------------------------------------------------------------------
// // Envoi effectif d'un buffer
// // -----------------------------------------------------------------------------

// void WebSocketTxManager::sendBuffer(
//     Buffer* buffer
// )
// {
//     if (buffer == nullptr) {
//         return;
//     }

//     httpd_ws_frame_t frame{};

//     frame.type =
//         buffer->frameType;

//     frame.payload =
//         buffer->data.data();

//     frame.len =
//         buffer->size;

//     const int fd = buffer->fd;

//     const esp_err_t result =
//         httpd_ws_send_frame_async(
//             _server,
//             fd,
//             &frame
//         );

//     {
//         const LockGuard lock(_mutex);

//         if (!lock.locked()) {
//             /*
//              * Dans la pratique, portMAX_DELAY implique que cet échec
//              * ne devrait pas se produire avec un mutex valide.
//              */
//             return;
//         }

//         if (result == ESP_OK) {
//             ++_sentFrames;
//         } else {
//             ++_failedFrames;

//             ESP_LOGW(
//                 TAG,
//                 "WebSocket send failed: "
//                 "buffer=%u, fd=%d, error=%s",
//                 buffer->id,
//                 fd,
//                 esp_err_to_name(result)
//             );
//         }

//         /*
//          * Le buffer est toujours libéré, même si le client
//          * WebSocket est déconnecté ou si l'envoi échoue.
//          */
//         releaseBufferLocked(buffer);
//     }
// }

// // -----------------------------------------------------------------------------
// // Nettoyage des buffers inutilisés
// // -----------------------------------------------------------------------------

// std::size_t WebSocketTxManager::cleanup()
// {
//     if (_mutex == nullptr) {
//         return 0;
//     }

//     const std::uint64_t currentTime =
//         nowUs();

//     const LockGuard lock(_mutex);

//     if (
//         !lock.locked() ||
//         _buffers.size() <= minBuffers
//     ) {
//         return 0;
//     }

//     std::size_t removed = 0;

//     auto iterator =
//         _buffers.begin();

//     while (
//         iterator != _buffers.end() &&
//         _buffers.size() > minBuffers
//     ) {
//         const Buffer& buffer =
//             **iterator;

//         /*
//          * Seuls les buffers Available peuvent être détruits.
//          */
//         if (
//             buffer.state !=
//             BufferState::Available
//         ) {
//             ++iterator;
//             continue;
//         }

//         const std::uint64_t idleDuration =
//             currentTime -
//             buffer.stateChangedAtUs;

//         if (
//             idleDuration <
//             idleTimeoutUs
//         ) {
//             ++iterator;
//             continue;
//         }

//         ESP_LOGI(
//             TAG,
//             "Removing idle TX buffer %u",
//             buffer.id
//         );

//         iterator =
//             _buffers.erase(iterator);

//         ++removed;
//     }

//     if (removed != 0) {
//         ESP_LOGI(
//             TAG,
//             "Cleanup removed %zu buffer(s), "
//             "remaining=%zu",
//             removed,
//             _buffers.size()
//         );
//     }

//     return removed;
// }

// // -----------------------------------------------------------------------------
// // Statistiques
// // -----------------------------------------------------------------------------

// WebSocketTxManager::Statistics
// WebSocketTxManager::statistics() const
// {
//     Statistics result{};

//     if (_mutex == nullptr) {
//         return result;
//     }

//     const LockGuard lock(_mutex);

//     if (!lock.locked()) {
//         return result;
//     }

//     result.allocated =
//         _buffers.size();

//     result.queueSize =
//         _queueSize;

//     result.maxQueueDepth =
//         _maxQueueDepth;

//     result.workerScheduled =
//         _workerScheduled;

//     result.sentFrames =
//         _sentFrames;

//     result.droppedFrames =
//         _droppedFrames;

//     result.failedFrames =
//         _failedFrames;

//     for (const auto& buffer : _buffers) {
//         switch (buffer->state) {
//             case BufferState::Available:
//                 ++result.available;
//                 break;

//             case BufferState::Acquired:
//                 ++result.acquired;
//                 break;

//             case BufferState::Queued:
//                 ++result.queued;
//                 break;

//             case BufferState::Sending:
//                 ++result.sending;
//                 break;
//         }
//     }

//     return result;
// }

// // -----------------------------------------------------------------------------
// // Temps
// // -----------------------------------------------------------------------------

// std::uint64_t WebSocketTxManager::nowUs()
// {
//     return static_cast<std::uint64_t>(
//         esp_timer_get_time()
//     );
// }

}