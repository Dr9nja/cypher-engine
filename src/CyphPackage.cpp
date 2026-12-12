#include "CyphPackage.hpp"
#include "ReadFile.hpp"

#include <nlohmann/json.hpp>

#include <string>
#include <vector>

namespace ceng {
//second namespace to leave inside functions private for this file
namespace {

constexpr std::size_t header_size = 10;
constexpr std::uint16_t supported_version = 1;

std::uint16_t read_u16_le(
    const std::vector<std::uint8_t>& bytes,
    std::size_t offset
) {
    /*explicitly converting a byte into 16-but unsigned integer before
      combining and shifting :P */
    return static_cast<std::uint16_t>(bytes[offset]) |
            (static_cast<std::uint16_t>(bytes[offset + 1]) << 8);
}}
}

