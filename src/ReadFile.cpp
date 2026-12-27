#include "ReadFile.hpp"

#include <fstream>
#include <iterator>
#include <stdexcept>
#include "Ansi.hpp"

std::vector<std::uint8_t> read_file_bytes(
    const std::string& filepath
){
    std::ifstream file(filepath, std::ios::binary);

    if (!file){ /*using rintime error so CLI can then use e.what()
                to declare what went wrong */
        throw std::runtime_error (
           ansi::red_text("Could not open file: " + filepath)
        );
    }

        // uint8_t stands for unsigned integer of 8 bits
    return std::vector<std::uint8_t>(
        std::istreambuf_iterator<char>(file),
        std::istreambuf_iterator<char>()
    );  
}