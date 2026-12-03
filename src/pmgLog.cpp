#include "pmgLog.hpp"

#include "esp_log.h"
#include <cstdarg>
#include <cstring>
#include <cstddef>
#include <cstdint>

namespace pmg::core {

    Log* Log::get() {
        static Log instance;
        return &instance;
    }

    void Log::begin() { _subCategoryCount = 0; }

    bool Log::enableSubCategory(Log::log_category category, const char* subCategory) {

        if (subCategory == nullptr || subCategory[0] == '\0') return false;

        // Already registered
        if (auto* entry = findSubCategory(category, subCategory)) {
            entry->enabled = true;
            return true;
        }

        // No more space for a new sub category
        if (_subCategoryCount >= MAX_SUB_CATEGORIES) return false;

        // Too long
        if (std::strlen(subCategory) >= MAX_SUB_CATEGORY_LENGTH) return false;

        auto& entry = subCategories[_subCategoryCount];
        entry.category = category;

        std::strncpy(entry.name, subCategory, MAX_SUB_CATEGORY_LENGTH - 1);

        entry.name[MAX_SUB_CATEGORY_LENGTH - 1] = '\0';
        entry.enabled = true;

        ++_subCategoryCount;

        return true;

        
    }

    void Log::disableSubCategory(Log::log_category category, const char* subCategory) {

        if (auto* entry = findSubCategory(category, subCategory)) {
            entry->enabled = false;
        }

    }

    bool Log::isSubCategoryEnabled(Log::log_category category, const char* subCategory) {
        return isRuntimeEnabled(category, subCategory);
    }
   
    bool Log::isRuntimeEnabled(Log::log_category category, const char* subCategory) {

        const auto* entry = findSubCategory(category, subCategory);
        return entry != nullptr && entry->enabled;

    }

    Log::log_subcategory* Log::findSubCategory(log_category category, const char* name) {

        if (name == nullptr) return nullptr;

        for (std::size_t i = 0; i < _subCategoryCount; ++i) {
            if (subCategories[i].category == category && std::strcmp(subCategories[i].name, name) == 0) return &subCategories[i];
        }

        return nullptr;

    }

    void Log::write(Log::log_category category, const char* subCategory, const char* format, ...) {

        if (format == nullptr) return;

        if (!isRuntimeEnabled(category, subCategory)) return;

        const char* categoryName = nullptr;

        switch (category) {
            case log_category::System:
                categoryName = "SYSTEM";
                break;

            case log_category::Network:
                categoryName = "NETWORK";
                break;

            case log_category::Application:
                categoryName = "APPLICATION";
                break;
        }

        va_list args;
        va_start(args, format);

        esp_log_writev(
            ESP_LOG_INFO,
            subCategory,
            format,
            args
        );

        va_end(args);

    }

}