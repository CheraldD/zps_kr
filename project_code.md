# Исходный код проекта
Сгенерировано автоматически: 2026-06-10 16:01:33

## Файл: unprotected/encryptor.cpp
```cpp
#include "encryptor.h"
#include <iostream>
#include <fstream>
#include <filesystem>

namespace EncryptorModule {

    bool process_file(const std::string& in_path, const std::string& out_path, const std::string& password, bool is_demo) {
        
        // Проверка функционального ограничения (не больше 10 Кб для демо-режима)
        if (is_demo) {
            try {
                auto file_size = std::filesystem::file_size(in_path);
                const uintmax_t DEMO_LIMIT = 10 * 1024; // 10 Кб
                if (file_size > DEMO_LIMIT) {
                    std::cerr << "[ОШИБКА ДЕМО-РЕЖИМА] Файл превышает ограничение в 10 Кб!\n";
                    std::cerr << "Текущий размер файла: " << file_size << " байт.\n";
                    return false;
                }
            } catch (const std::filesystem::filesystem_error& e) {
                std::cerr << "Ошибка доступа к файлу: " << e.what() << '\n';
                return false;
            }
        }

        // Читаем входной файл
        std::ifstream input_file(in_path, std::ios::binary);
        if (!input_file.is_open()) {
            std::cerr << "Не удалось открыть входной файл: " << in_path << '\n';
            return false;
        }

        // Подготавливаем выходной файл
        std::ofstream output_file(out_path, std::ios::binary);
        if (!output_file.is_open()) {
            std::cerr << "Не удалось создать выходной файл: " << out_path << '\n';
            return false;
        }

        // Простой алгоритм поточного шифрования (XOR)
        char byte;
        size_t pass_len = password.length();
        size_t i = 0;

        while (input_file.get(byte)) {
            // Выполняем XOR текущего байта с текущим байтом пароля
            byte ^= password[i % pass_len];
            output_file.put(byte);
            i++;
        }

        input_file.close();
        output_file.close();
        return true;
    }
}
```

## Файл: unprotected/main.cpp
```cpp
#include <iostream>
#include "license.h"
#include "encryptor.h"

void print_usage() {
    std::cout << "Использование:\n";
    std::cout << "./app <входной_файл> <выходной_файл> <пароль_файла> [лицензионный_ключ]\n";
    std::cout << "Пример: ./app secret.txt secret.enc my_pass\n";
    std::cout << "Ограничения демо-версии: Размер файла < 10 Кб, триал 14 дней.\n";
}

int main(int argc, char* argv[]) {
    if (argc < 4) {
        print_usage();
        return 1;
    }

    std::string input_file = argv[1];
    std::string output_file = argv[2];
    std::string file_password = argv[3];
    std::string license_key = (argc >= 5) ? argv[4] : "";

    bool is_registered = LicenseModule::is_registered(license_key);

    if (is_registered) {
        std::cout << "[INFO] Лицензия успешно подтверждена. Полный доступ открыт.\n";
    } else {
        std::cout << "[INFO] Программа работает в демонстрационном режиме.\n";
        if (!LicenseModule::is_trial_valid()) {
            return 1;
        }
    }

    std::cout << "Начало обработки файла...\n";
    bool success = EncryptorModule::process_file(input_file, output_file, file_password, !is_registered);

    if (success) {
        std::cout << "Файл успешно обработан: " << output_file << "\n";
        return 0;
    } else {
        std::cout << "Ошибка при обработке файла.\n";
        return 1;
    }
}
```

## Файл: unprotected/enc.txt
```text
test

```

## Файл: unprotected/.trial_data.txt
```text
1812627943

```

## Файл: unprotected/license.cpp
```cpp
#include "license.h"
#include <iostream>
#include <fstream>
#include <chrono>
#include <sys/stat.h>
#include <cstring>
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
        std::string expected_key = hwid + "-THEANSWER42";
        return (strcmp(input_key.c_str(), expected_key.c_str()) == 0);
    }

    bool is_trial_valid() {
        const std::string trial_file = ".trial_data.txt";
        auto now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());

        std::ifstream file(trial_file);
        if (!file.is_open()) {
            std::ofstream new_file(trial_file);
            new_file << now;
            new_file.close();
            return true;
        }

        time_t first_launch;
        file >> first_launch;
        file.close();

        const int TRIAL_PERIOD_SEC = 1;
        
        if (now - first_launch > TRIAL_PERIOD_SEC) {
            std::cerr << "[ОШИБКА] Пробный период (14 дней) истек!\n";
            return false;
        }

        return true;
    }

}
```

## Файл: unprotected/license.h
```cpp
#include <string>

namespace LicenseModule {
    // Получение уникального идентификатора оборудования
    std::string get_hwid();
    
    // Проверка правильности введенного ключа
    bool is_registered(const std::string& input_key);
    
    // Проверка 14-дневного триала (возвращает false, если триал истек)
    bool is_trial_valid();
}
```

## Файл: unprotected/encryptor.h
```cpp
#include <string>

namespace EncryptorModule {
    // Шифрует/расшифровывает файл, накладывает демо-ограничения, если is_demo = true
    bool process_file(const std::string& in_path, 
                      const std::string& out_path, 
                      const std::string& password, 
                      bool is_demo);
}

```

## Файл: protected/encryptor.cpp
```cpp
#include "encryptor.h"
#include <iostream>
#include <fstream>
#include <filesystem>

namespace EncryptorModule {

    bool process_file(const std::string& in_path, const std::string& out_path, const std::string& password, bool is_demo) {
        
        // Проверка функционального ограничения (не больше 10 Кб для демо-режима)
        if (is_demo) {
            try {
                auto file_size = std::filesystem::file_size(in_path);
                const uintmax_t DEMO_LIMIT = 10 * 1024; // 10 Кб
                if (file_size > DEMO_LIMIT) {
                    std::cerr << "[ОШИБКА ДЕМО-РЕЖИМА] Файл превышает ограничение в 10 Кб!\n";
                    std::cerr << "Текущий размер файла: " << file_size << " байт.\n";
                    return false;
                }
            } catch (const std::filesystem::filesystem_error& e) {
                std::cerr << "Ошибка доступа к файлу: " << e.what() << '\n';
                return false;
            }
        }

        // Читаем входной файл
        std::ifstream input_file(in_path, std::ios::binary);
        if (!input_file.is_open()) {
            std::cerr << "Не удалось открыть входной файл: " << in_path << '\n';
            return false;
        }

        // Подготавливаем выходной файл
        std::ofstream output_file(out_path, std::ios::binary);
        if (!output_file.is_open()) {
            std::cerr << "Не удалось создать выходной файл: " << out_path << '\n';
            return false;
        }

        // Простой алгоритм поточного шифрования (XOR)
        char byte;
        size_t pass_len = password.length();
        size_t i = 0;

        while (input_file.get(byte)) {
            // Выполняем XOR текущего байта с текущим байтом пароля
            byte ^= password[i % pass_len];
            output_file.put(byte);
            i++;
        }

        input_file.close();
        output_file.close();
        return true;
    }
}
```

## Файл: protected/main.cpp
```cpp
#include <iostream>
#include "license.h"
#include "encryptor.h"

void print_usage() {
    std::cout << "Использование:\n";
    std::cout << "./app <входной_файл> <выходной_файл> <пароль_файла> [лицензионный_ключ]\n";
    std::cout << "Пример: ./app secret.txt secret.enc my_pass\n";
    std::cout << "Ограничения демо-версии: Размер файла < 10 Кб, триал 14 дней.\n";
}

int main(int argc, char* argv[]) {
    if (argc < 4) {
        print_usage();
        return 1;
    }

    std::string input_file = argv[1];
    std::string output_file = argv[2];
    std::string file_password = argv[3];
    std::string license_key = (argc >= 5) ? argv[4] : "";

    bool is_registered = LicenseModule::is_registered(license_key);

    if (is_registered) {
        std::cout << "[INFO] Лицензия успешно подтверждена. Полный доступ открыт.\n";
    } else {
        std::cout << "[INFO] Программа работает в демонстрационном режиме.\n";
        // Проверяем срок триала только для неавторизованных пользователей
        if (!LicenseModule::is_trial_valid()) {
            return 1; // Завершаем программу, если 14 дней истекли
        }
    }

    std::cout << "Начало обработки файла...\n";
    bool success = EncryptorModule::process_file(input_file, output_file, file_password, !is_registered);

    if (success) {
        std::cout << "Файл успешно обработан: " << output_file << "\n";
        return 0;
    } else {
        std::cout << "Ошибка при обработке файла.\n";
        return 1;
    }
}
```

## Файл: protected/enc.txt
```text
test

```

## Файл: protected/.trial_data.txt
```text
1812627943

```

## Файл: protected/license.cpp
```cpp
#include "license.h"
#include <iostream>
#include <fstream>
#include <chrono>
#include <sys/stat.h>
#include <cstring>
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
        std::string expected_key = hwid + "-THEANSWER42";
        return (strcmp(input_key.c_str(), expected_key.c_str()) == 0);
    }

    bool is_trial_valid() {
        const std::string trial_file = ".trial_data.txt";
        auto now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());

        std::ifstream file(trial_file);
        if (!file.is_open()) {
            std::ofstream new_file(trial_file);
            new_file << now;
            new_file.close();
            return true;
        }

        time_t first_launch;
        file >> first_launch;
        file.close();

        const int TRIAL_PERIOD_SEC = 1;
        
        if (now - first_launch > TRIAL_PERIOD_SEC) {
            std::cerr << "[ОШИБКА] Пробный период (14 дней) истек!\n";
            return false;
        }

        return true;
    }

}
```

## Файл: protected/license.h
```cpp
#include <string>

namespace LicenseModule {
    // Получение уникального идентификатора оборудования
    std::string get_hwid();
    
    // Проверка правильности введенного ключа
    bool is_registered(const std::string& input_key);
    
    // Проверка 14-дневного триала (возвращает false, если триал истек)
    bool is_trial_valid();
}
```

## Файл: protected/encryptor.h
```cpp
#include <string>

namespace EncryptorModule {
    // Шифрует/расшифровывает файл, накладывает демо-ограничения, если is_demo = true
    bool process_file(const std::string& in_path, 
                      const std::string& out_path, 
                      const std::string& password, 
                      bool is_demo);
}

```

