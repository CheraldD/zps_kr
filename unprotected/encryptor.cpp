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