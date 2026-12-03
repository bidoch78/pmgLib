#include "pmgLockGuard.hpp"

namespace pmg::core {

    LockGuard::LockGuard(SemaphoreHandle_t mutex) : _mutex(mutex) {
        if (_mutex != nullptr) {
            _locked = xSemaphoreTake(_mutex, portMAX_DELAY) == pdTRUE;
        }
    }

    LockGuard::~LockGuard() {
        if (_locked && _mutex != nullptr) xSemaphoreGive(_mutex);
    }

    bool LockGuard::locked() const { return _locked; }

}