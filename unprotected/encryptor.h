#include <string>

namespace EncryptorModule {
    // Шифрует/расшифровывает файл, накладывает демо-ограничения, если is_demo = true
    bool process_file(const std::string& in_path, 
                      const std::string& out_path, 
                      const std::string& password, 
                      bool is_demo);
}
