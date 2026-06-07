#include "license.h"
#include <iostream>
#include <fstream>
#include <chrono>
#include <sys/stat.h>

namespace LicenseModule {

    std::string get_hwid() {
        std::ifstream file("/etc/machine-id");
        std::string hwid;
        if (file.is_open()) {
            std::getline(file, hwid);
            file.close();
        } else {
            hwid = "UNKNOWN_HWID";
        }
        return hwid;
    }

    bool is_registered(const std::string& input_key) {
        if (input_key.empty()) return false;

        std::string hwid = get_hwid();
        // ПРОСТЕЙШИЙ АЛГОРИТМ для демо-версии:
        // Эталонный ключ = HWID + "-SECRET2024"
        std::string expected_key = hwid + "-SECRET2024";

        // Функция == под капотом вызовет strcmp, которую можно перехватить через ltrace
        return (input_key == expected_key);
    }

    bool is_trial_valid() {
        const std::string trial_file = ".trial_data.txt";
        auto now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());

        std::ifstream file(trial_file);
        if (!file.is_open()) {
            // Первый запуск программы, создаем скрытый файл с датой установки
            std::ofstream new_file(trial_file);
            new_file << now;
            new_file.close();
            return true;
        }

        // Читаем дату первого запуска
        time_t first_launch;
        file >> first_launch;
        file.close();

        // 14 дней = 14 * 24 * 60 * 60 = 1209600 секунд
        const int TRIAL_PERIOD_SEC = 14 * 24 * 60 * 60;
        
        if (now - first_launch > TRIAL_PERIOD_SEC) {
            std::cerr << "[ОШИБКА] Пробный период (14 дней) истек!\n";
            return false;
        }

        return true;
    }

}