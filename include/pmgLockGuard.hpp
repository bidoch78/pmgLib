#pragma once

#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

namespace pmg::core {

    class LockGuard {

        public:

            explicit LockGuard(SemaphoreHandle_t mutex);
            ~LockGuard();

            //remove copy constructor & copy assignment operator (too dangerous)
            LockGuard(const LockGuard&) = delete;
            LockGuard& operator=(const LockGuard&) = delete;

            bool locked() const;

        private:

            SemaphoreHandle_t _mutex = nullptr;
            bool _locked = false;

    };

}