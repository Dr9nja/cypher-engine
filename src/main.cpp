#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include <ReadFile.hpp> // to move code to another file

using namespace std;

vector<uint8_t> read_file_bytes(const string& filepath) {
    ifstream file(filepath, ios::binary | ios::ate);
    if (!file) return {}; // empty vector (array) if no file
    
    streampos file_buffer = file.tellg();
    
    cout << file_buffer << "\n";
}


/* char* acts as a pointer (character pointer)
that holds command-line arguments passed to
the program when executed. */

int main(int argc, char* argv[]){
    if (argc< 2) { // we are cheching if count less than 2
        cout << "ceng v0.1.0 \nCypher Engine CLI\n";
        cout << "Usage: ceng read -file <path> [-key <hex>]\n";
        return 0; // 0 to indicate successful execution
    }

    string command = argv[1];
    if (command == "read") { //simple .cyph package file reader
        string filePath;
        string key;

        for (int i = 2; i < argc; ++i){
            string arg = argv[i];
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
            cerr << "Error! Missing -file <path>\n";
            return 1; // 1 to indicate error
        }

        // checks if the file exists and it can be opened

        ifstream file(filePath, ios::binary);
        if (!file){
            cerr << "Error! Could not open the file: " << filePath << "\n";
            return 1;
        }

        // uint8_t stands for unsigned integer of 8 bits

        vector<uint8_t> bytes((istreambuf_iterator<char>(file)),
            istreambuf_iterator<char>());

        cout << "Opened: " << filePath << " (" << bytes.size() << " bites)\n";
        cout << "Key provided: " << (key.empty() ? "no" : "yes") << "\n";
    }

    return 0; // 0 to indicate successful execution
    
}