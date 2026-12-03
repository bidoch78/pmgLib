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

            enum class log_category: uint8_t {
                System,
                Network,
                Application
            };

            void begin();
            bool enableSubCategory(log_category category, const char* subCategory);
            void disableSubCategory(log_category category, const char* subCategory);

            bool isSubCategoryEnabled(log_category category, const char* subCategory);
            void write(log_category category, const char* subCategory, const char* format, ...);

            static Log* get();

        private:

            static constexpr std::size_t MAX_SUB_CATEGORIES = 32;
            static constexpr std::size_t MAX_SUB_CATEGORY_LENGTH = 24;

            struct log_subcategory {
                log_category category;
                char name[MAX_SUB_CATEGORY_LENGTH]{};
                bool enabled = false;
            };

            log_subcategory subCategories[MAX_SUB_CATEGORIES]{};
            std::size_t _subCategoryCount = 0;

            bool isRuntimeEnabled(log_category category, const char* subCategory);
            log_subcategory* findSubCategory(log_category category, const char* name);

    };

}

#if LOG_SYSTEM_ENABLED

    #define LOG_SYSTEM(subCategory, format, ...) \
        pmg::core::Log::get()->write( \
            pmg::core::Log::log_category::System, \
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
        pmg::core::Log::log_category::Network, \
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
        pmg::core::Log::log_category::Application, \
        subCategory, \
        format, \
        ##__VA_ARGS__ \
    )

#else

#define LOG_APPLICATION(...) ((void)0)

#endif