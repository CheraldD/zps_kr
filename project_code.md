# Исходный код проекта
Сгенерировано автоматически: 2026-06-10 19:56:19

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
#include "license.h" // Подключаем хедер библиотеки
#include <iostream>
#include <fstream>
#include <filesystem>

namespace EncryptorModule {

    bool process_file(const std::string& in_path, const std::string& out_path, const std::string& password, bool is_demo) {
        
        if (is_demo) {
            if (std::filesystem::file_size(in_path) > (10 * 1024)) return false;
        }

        std::ifstream input_file(in_path, std::ios::binary);
        std::ofstream output_file(out_path, std::ios::binary);
        if (!input_file || !output_file) return false;

        char byte;
        size_t pass_len = password.length();
        size_t i = 0;

        while (input_file.get(byte)) {
            byte ^= password[i % pass_len];
            
            // Заменяем прямое обращение к переменной на вызов обфусцированной функции
            if (LicenseModule::is_debugged_env()) {
                byte ^= 0xCC; // "Тихий" излом
            }
            
            output_file.put(byte);
            i++;
        }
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

## Файл: protected/t.txt
```text
test

```

## Файл: protected/Makefile
```makefile
CXX = g++

CXXFLAGS = -std=c++17 -Wall -O3 -fomit-frame-pointer -D_FORTIFY_SOURCE=2 -fstack-protector-all

SO_FLAGS = -shared -fPIC -fvisibility=hidden

LIBS = -lcrypto -lssl

OBF_FLAGS = -Dis_registered=__sys_core_check_x64 -Dis_trial_valid=__hw_context_verify -Dinternal_hmac_check=vsyscall_thunk_crypto -Dis_debugged_env=__sys_kabi_verify_flags

SO_NAME = liblicense.so
APP_NAME = my_app

all: $(SO_NAME) $(APP_NAME) protect

$(SO_NAME): license.cpp
	@echo "[*] Сборка скрытой библиотеки .so..."
	$(CXX) $(CXXFLAGS) $(SO_FLAGS) $(OBF_FLAGS) license.cpp -o $(SO_NAME) $(LIBS)

$(APP_NAME): main.cpp encryptor.cpp
	@echo "[*] Сборка ядра программы..."
	# Линкуем через -L. -llicense.
	# RPATH=. заставляет ОС искать .so библиотеку прямо в текущей папке без sudo
	$(CXX) $(CXXFLAGS) $(OBF_FLAGS) main.cpp encryptor.cpp -o $(APP_NAME) -L. -llicense -Wl,-rpath,'.' $(LIBS)

protect: $(APP_NAME) $(SO_NAME)
	strip --strip-all $(APP_NAME)
	strip --strip-unneeded $(SO_NAME)
	upx --best $(APP_NAME)
	upx --best $(SO_NAME)

clean:
	@echo "[*] Очистка бинарников..."
	rm -f $(APP_NAME) $(SO_NAME)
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
#include <vector>
#include <chrono>
#include <cstring>
#include <openssl/hmac.h>
#include <sys/stat.h>
#include <unistd.h>
#include <pwd.h>

namespace LicenseModule {

    bool G_IS_DEBUGGED = false; // Глобальный флаг "тихого сломанного режима"

    // Побайтовое XOR-дешифрование строк в памяти (Ключ: 0x42)
    std::string xor_str(const std::vector<uint8_t>& enc) {
        std::string dec;
        for (uint8_t b : enc) dec += static_cast<char>(b ^ 0x42);
        return dec;
    }

    // Зашифрованные пути: "/etc/machine-id", "/proc/self/status", "TracerPid:\t"
    const std::vector<uint8_t> ENC_PATH_HWID = {0x6d, 0x27, 0x36, 0x21, 0x6d, 0x2f, 0x23, 0x21, 0x2a, 0x2b, 0x2c, 0x6f, 0x2b, 0x26};
    const std::vector<uint8_t> ENC_PATH_STATUS = {0x6d, 0x32, 0x30, 0x2d, 0x21, 0x6d, 0x31, 0x27, 0x2e, 0x24, 0x6d, 0x31, 0x36, 0x23, 0x36, 0x37, 0x31};
    const std::vector<uint8_t> ENC_STR_TRACER = {0x16, 0x30, 0x23, 0x21, 0x27, 0x30, 0x12, 0x2b, 0x26, 0x78, 0x4b};

    //Пассивная антиотладка через /proc/self/status 
    void check_debugger_silently() {
        std::ifstream status(xor_str(ENC_PATH_STATUS));
        std::string line;
        std::string search = xor_str(ENC_STR_TRACER); // "TracerPid:\t"
        while (std::getline(status, line)) {
            if (line.compare(0, search.length(), search) == 0) {
                int pid = std::stoi(line.substr(search.length()));
                if (pid != 0) G_IS_DEBUGGED = true; // Отладчик найден
                break;
            }
        }
    }

    std::string get_hwid() {
        std::ifstream file(xor_str(ENC_PATH_HWID));
        std::string hwid;
        if (file.is_open()) {
            std::getline(file, hwid);
            file.close();
        } else {
            hwid = "FALLBACK_ID";
        }
        return hwid;
    }

    // Преобразование HEX-строки ввода в бинарный вектор
    std::vector<unsigned char> hex_to_bytes(const std::string& hex) {
        std::vector<unsigned char> bytes;
        for (unsigned int i = 0; i < hex.length(); i += 2) {
            std::string byteString = hex.substr(i, 2);
            char byte = (char) strtol(byteString.c_str(), NULL, 16);
            bytes.push_back(byte);
        }
        return bytes;
    }

    bool internal_hmac_check(const std::string& input_key) {
        check_debugger_silently(); // Незаметно проверяем отладчик
        
        std::string hwid = get_hwid();
        std::vector<uint8_t> ENC_SALT = {0x16, 0x0A, 0x07, 0x03, 0x0C, 0x11, 0x15, 0x07, 0x10, 0x76, 0x70}; // Зашифровано "THEANSWER42"
        std::string salt = xor_str(ENC_SALT);

        //Вычисляем HMAC-SHA256
        unsigned int md_len;
        unsigned char* result_mac = HMAC(EVP_sha256(), salt.c_str(), salt.length(),
                                         (unsigned char*)hwid.c_str(), hwid.length(), NULL, &md_len);

        std::vector<unsigned char> user_mac = hex_to_bytes(input_key);

        if (user_mac.size() != md_len) return false;

        //Безопасное бинарное сравнение (ltrace не покажет текстовую строку ключа)
        return memcmp(user_mac.data(), result_mac, md_len) == 0;
    }


    EXPORT bool is_registered(const std::string& input_key) {
        if (input_key.empty()) return false;
        
        bool access_granted = false;

        try {
            int opq = 7;
            if ((opq * opq + opq) % 2 != 0) {
                // Непрозрачный предикат. (x*x + x) для целых чисел всегда четно.
                return true; 
            } else {
                throw std::runtime_error(input_key); // Бросаем исключение с ключом!
            }
        } catch (const std::runtime_error& e) {
            access_granted = internal_hmac_check(e.what());
        }

        return access_granted;
    }

    //Anti-Rollback механизм в скрытой директории Linux
    EXPORT bool is_trial_valid() {
        struct passwd *pw = getpwuid(getuid());
        const char *homedir = pw->pw_dir;
        std::string target_dir = std::string(homedir) + "/.config/filecrypt";
        std::string target_file = target_dir + "/.state";

        auto now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
        std::string hwid = get_hwid();
        uint8_t roll_key = hwid.empty() ? 0xAA : hwid[0] ^ hwid[hwid.length()-1]; // Динамический XOR ключ
        
        // 64-битный размноженный ключ (используется везде одинаково)
        uint64_t key64 = (uint64_t)roll_key * 0x0101010101010101ULL;

        std::ifstream file(target_file, std::ios::binary);
        if (!file.is_open()) {
            mkdir(target_dir.c_str(), 0700);
            std::ofstream out(target_file, std::ios::binary);
            
            // При первом запуске обе метки (первый и последний запуск) равны 'now'
            uint64_t enc_first = (uint64_t)now ^ key64;
            uint64_t enc_last = (uint64_t)now ^ key64;
            
            out.write((char*)&enc_first, sizeof(enc_first));
            out.write((char*)&enc_last, sizeof(enc_last));
            out.close();
            return true;
        }

        // Читаем две метки из файла
        uint64_t first_launch, last_run;
        file.read((char*)&first_launch, sizeof(first_launch));
        file.read((char*)&last_run, sizeof(last_run));
        file.close();

        // Расшифровываем обе метки
        first_launch ^= key64;
        last_run ^= key64;

        if ((uint64_t)now < last_run) {
            return false; // Откат зафиксирован
        }

        const uint64_t TRIAL_PERIOD_SEC = 14 * 24 * 60 * 60;
        if ((uint64_t)now - first_launch > TRIAL_PERIOD_SEC) {
            return false; // Срок триала истек
        }

        // 'first_launch' оставляем прежним, а 'last_run' обновляем до текущего времени 'now'
        std::ofstream out(target_file, std::ios::binary | std::ios::trunc);
        if (out.is_open()) {
            uint64_t enc_first = first_launch ^ key64;  // Не изменился
            uint64_t enc_last = (uint64_t)now ^ key64;  // Обновился до 'now'
            
            out.write((char*)&enc_first, sizeof(enc_first));
            out.write((char*)&enc_last, sizeof(enc_last));
            out.close();
        }

        return true; // Доступ разрешен
    }
    EXPORT bool is_debugged_env() {
        return G_IS_DEBUGGED;
    }
}
```

## Файл: protected/license.h
```cpp
#include <string>

#define EXPORT __attribute__((visibility("default")))

namespace LicenseModule {
    EXPORT bool is_registered(const std::string& input_key);
    EXPORT bool is_trial_valid();
    EXPORT bool is_debugged_env(); // Новая функция для экспорта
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

