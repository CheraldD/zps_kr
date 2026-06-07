#include <string>

namespace LicenseModule {
    // Получение уникального идентификатора оборудования
    std::string get_hwid();
    
    // Проверка правильности введенного ключа
    bool is_registered(const std::string& input_key);
    
    // Проверка 14-дневного триала (возвращает false, если триал истек)
    bool is_trial_valid();
}