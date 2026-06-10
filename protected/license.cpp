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

    // 1. Побайтовое XOR-дешифрование строк в памяти (Ключ: 0x42)
    std::string xor_str(const std::vector<uint8_t>& enc) {
        std::string dec;
        for (uint8_t b : enc) dec += static_cast<char>(b ^ 0x42);
        return dec;
    }

    // Зашифрованные пути: "/etc/machine-id", "/proc/self/status", "TracerPid:\t"
    const std::vector<uint8_t> ENC_PATH_HWID = {0x6d, 0x27, 0x36, 0x21, 0x6d, 0x2f, 0x23, 0x21, 0x2a, 0x2b, 0x2c, 0x6f, 0x2b, 0x26};
    const std::vector<uint8_t> ENC_PATH_STATUS = {0x6d, 0x32, 0x30, 0x2d, 0x21, 0x6d, 0x31, 0x27, 0x2e, 0x24, 0x6d, 0x31, 0x36, 0x23, 0x36, 0x37, 0x31};
    const std::vector<uint8_t> ENC_STR_TRACER = {0x16, 0x30, 0x23, 0x21, 0x27, 0x30, 0x12, 0x2b, 0x26, 0x78, 0x4b};

    // 2. Пассивная антиотладка через /proc/self/status (Silent Crash)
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

    // Рельная логика проверки лицензии, скрытая из основного потока
    bool internal_hmac_check(const std::string& input_key) {
        check_debugger_silently(); // Незаметно проверяем отладчик
        
        std::string hwid = get_hwid();
        std::vector<uint8_t> ENC_SALT = {0x11, 0x03, 0x0e, 0x16, 0x7d, 0x70, 0x72, 0x76}; // Зашифровано "SALT_2024"
        std::string salt = xor_str(ENC_SALT);

        // 3. Вычисляем HMAC-SHA256 (невозможно восстановить "ключ" из памяти, хешируется железо)
        unsigned int md_len;
        unsigned char* result_mac = HMAC(EVP_sha256(), salt.c_str(), salt.length(),
                                         (unsigned char*)hwid.c_str(), hwid.length(), NULL, &md_len);

        std::vector<unsigned char> user_mac = hex_to_bytes(input_key);

        if (user_mac.size() != md_len) return false;

        // 4. Безопасное бинарное сравнение (ltrace не покажет текстовую строку ключа)
        return memcmp(user_mac.data(), result_mac, md_len) == 0;
    }

    // Экспортируемая функция
    EXPORT bool is_registered(const std::string& input_key) {
        if (input_key.empty()) return false;
        
        bool access_granted = false;

        // 5. Обфускация потока управления через Exceptions + Opaque Predicates
        try {
            int opq = 7;
            if ((opq * opq + opq) % 2 != 0) {
                // Непрозрачный предикат. (x*x + x) для целых чисел ВСЕГДА четно.
                // Это ложная ветка. Декомпилятор (Ghidra) её нарисует, запутав аналитика.
                return true; 
            } else {
                throw std::runtime_error(input_key); // Бросаем исключение с ключом!
            }
        } catch (const std::runtime_error& e) {
            // Реальная проверка уехала внутрь таблиц исключений LSDA/eh_frame
            access_granted = internal_hmac_check(e.what());
        }

        return access_granted;
    }

    // 6. Anti-Rollback механизм в скрытой директории Linux
    EXPORT bool is_trial_valid() {
        struct passwd *pw = getpwuid(getuid());
        const char *homedir = pw->pw_dir;
        std::string target_dir = std::string(homedir) + "/.config/filecrypt";
        std::string target_file = target_dir + "/.state";

        auto now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
        std::string hwid = get_hwid();
        uint8_t roll_key = hwid.empty() ? 0xAA : hwid[0] ^ hwid[hwid.length()-1]; // Динамический XOR ключ

        std::ifstream file(target_file, std::ios::binary);
        if (!file.is_open()) {
            mkdir(target_dir.c_str(), 0700);
            std::ofstream out(target_file, std::ios::binary);
            uint64_t enc_time = (uint64_t)now ^ roll_key;
            out.write((char*)&enc_time, sizeof(enc_time));
            out.close();
            return true;
        }

        uint64_t saved_time;
        file.read((char*)&saved_time, sizeof(saved_time));
        file.close();

        saved_time ^= roll_key; // Расшифровка сохраненного времени

        if ((uint64_t)now < saved_time) {
            return false; // Откат системных часов зафиксирован (Anti-Rollback)
        }

        const uint64_t TRIAL_PERIOD_SEC = 14 * 24 * 60 * 60;
        if ((uint64_t)now - saved_time > TRIAL_PERIOD_SEC) {
            return false; // Время вышло
        }

        return true;
    }
    EXPORT bool is_debugged_env() {
        return G_IS_DEBUGGED;
    }
}