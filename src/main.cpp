#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>


std::vector<uint8_t> read_file_bytes(const std::string& filepath) {
    std::ifstream file(filepath, std::ios::binary | std::ios::ate);
    if (!file) return {}; // empty vector (array) if no file
    
    std::streampos file_buffer = file.tellg();
    
    std::cout << file_buffer << "\n";
}


/* char* acts as a pointer (character pointer)
that holds command-line arguments passed to
the program when executed. */

int main(int argc, char* argv[]){
    if (argc< 2) { // we are cheching if count less than 2
        std::cout << "ceng v0.1.0 \nCypher Engine CLI\n";
        std::cout << "Usage: ceng read -file <path> [-key <hex>]\n";
        return 0; // 0 to indicate successful execution
    }

    std::string command = argv[1];
    if (command == "read") { //simple .cyph package file reader
        std::string filePath;
        std::string key;

        for (int i = 2; i < argc; ++i){
            std::string arg = argv[i];
            if (arg == "-file" && i + 1 < argc) {
                filePath = argv[++i];
            }else if (arg == "-key" && i + 1 < argc) {
                key = argv[++i];
            }
        }

        /* error fallback
        cerr = error stream that works even if 
        program freezed or crashed */

        if (filePath.empty()) {
            std::cerr << "Error! Missing -file <path>\n";
            return 1; // 1 to indicate error
        }

        // checks if the file exists and it can be opened

        std::ifstream file(filePath, std::ios::binary);
        if (!file){
            std::cerr << "Error! Could not open the file: " << filePath << "\n";
            return 1;
        }

        // uint8_t stands for unsigned integer of 8 bits

        std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(file)),
            std::istreambuf_iterator<char>());

        std::cout << "Opened: " << filePath << " (" << bytes.size() << " bites)\n";
        std::cout << "Key provided: " << (key.empty() ? "no" : "yes") << "\n";
    }

    return 0; // 0 to indicate successful execution
    
}