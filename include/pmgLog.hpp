#pragma once

#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include "esp_log.h"

#ifndef LOG_SYSTEM_ENABLED
    #define LOG_SYSTEM_ENABLED 1
#endif

#ifndef LOG_NETWORK_ENABLED
    #define LOG_NETWORK_ENABLED 1
#endif

#ifndef LOG_APPLICATION_ENABLED
    #define LOG_APPLICATION_ENABLED 1
#endif

namespace pmg::core {

    class Log {

        public:

            #if LOG_APPLICATION_ENABLED
                static inline constexpr const char* STDOUTPUT      = "STDOUT";
                static inline constexpr const char* CONSTRnDESTR   = "CONSTRNDESTR";
                static inline constexpr const char* SENSORVALUES          = "SENSORVALUES";
            #endif

            #if LOG_SYSTEM_ENABLED
                static inline constexpr const char* STARTUP   = "startup";
                static inline constexpr const char* MEMORY    = "memory";
                static inline constexpr const char* STORAGE   = "storage";
                static inline constexpr const char* CONFIG    = "config";
            #endif

            #if LOG_NETWORK_ENABLED
                static inline constexpr const char* WIFI            = "wifi";
                static inline constexpr const char* HTTP            = "http";
                static inline constexpr const char* WEBSOCKET       = "websocket";
                static inline constexpr const char* WEBSOCKET_PING  = "websocket_ping";
                static inline constexpr const char* WEBSOCKET_MSG   = "websocket_msg";
            #endif

            enum class category: uint8_t {
                System,
                Network,
                Application
            };

            void begin();
            bool enableSubCategory(category category, const char* subCategory);
            void disableSubCategory(category category, const char* subCategory);

            bool isSubCategoryEnabled(category category, const char* subCategory);
            void write(category category, const char* subCategory, const char* format, ...);

            static Log* get();

        private:

            static constexpr std::size_t MAX_SUB_CATEGORIES = 32;
            static constexpr std::size_t MAX_SUB_CATEGORY_LENGTH = 24;

            struct subCategory {
                category logCategory;
                char name[MAX_SUB_CATEGORY_LENGTH]{};
                bool enabled = false;
            };

            subCategory subCategories[MAX_SUB_CATEGORIES]{};
            std::size_t _subCategoryCount = 0;

            bool isRuntimeEnabled(category category, const char* subCategory);
            subCategory* findSubCategory(category category, const char* name);

    };

}

#if LOG_SYSTEM_ENABLED

    #define LOG_SYSTEM(subCategory, format, ...) \
        pmg::core::Log::get()->write( \
            pmg::core::Log::category::System, \
            subCategory, \
            format, \
            ##__VA_ARGS__ \
        )

#else

    #define LOG_SYSTEM(...) ((void)0)

#endif

// ============================================================
// NETWORK logs
// ============================================================

#if LOG_NETWORK_ENABLED

#define LOG_NETWORK(subCategory, format, ...) \
    pmg::core::Log::get()->write( \
        pmg::core::Log::category::Network, \
        subCategory, \
        format, \
        ##__VA_ARGS__ \
    )

#else

#define LOG_NETWORK(...) ((void)0)

#endif

// ============================================================
// APPLICATION logs
// ============================================================

#if LOG_APPLICATION_ENABLED

#define LOG_APPLICATION(subCategory, format, ...) \
    pmg::core::Log::get()->write( \
        pmg::core::Log::category::Application, \
        subCategory, \
        format, \
        ##__VA_ARGS__ \
    )

#else

#define LOG_APPLICATION(...) ((void)0)

#endif