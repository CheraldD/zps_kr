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
            std::cout << "[INFO] Ошибка проверки триала.\n";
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