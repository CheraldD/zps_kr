#include <string>

#define EXPORT __attribute__((visibility("default")))

namespace LicenseModule {
    EXPORT bool is_registered(const std::string& input_key);
    EXPORT bool is_trial_valid();
    EXPORT bool is_debugged_env(); // Новая функция для экспорта
}