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