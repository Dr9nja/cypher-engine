#include "core/CyphPackage.hpp"
#include "core/ReadFile.hpp"

#include <nlohmann/json.hpp>

#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include <fstream>

namespace ceng {
//second namespace to leave inside functions private for this file
namespace {

constexpr std::size_t header_size = 10;
constexpr std::uint16_t supported_version = 1;

std::uint16_t read_u16_le(
    const std::vector<std::uint8_t>& bytes,
    std::size_t offset
) {
    /*explicitly converting a byte into 16-bit unsigned integer before
      combining and shifting :P */
    return static_cast<std::uint16_t>(bytes[offset]) |
            (static_cast<std::uint16_t>(bytes[offset + 1]) << 8);
}

std::uint32_t read_u32_le(
    const std::vector<std::uint8_t>& bytes,
    std::size_t offset
){
    //the same as read_u16_le, but this one makes byte into 32-bit
    return static_cast<std::uint32_t>(bytes[offset]) |
            (static_cast<std::uint32_t>(bytes[offset + 1]) << 8) |
            (static_cast<std::uint32_t>(bytes[offset + 2]) << 16) |
            (static_cast<std::uint32_t>(bytes[offset + 3]) << 24);
}

std::uint64_t read_unsigned(const nlohmann::json& value, const char* field) {
    if (!value.is_number_integer()) {
        throw std::runtime_error(
            std::string("Invalid .cypk manifest: '") + field + 
            "' must be an unsigned integer!"
        );
    }
    if (!value.is_number_unsigned() && value.get<std::int64_t>() < 0){
        throw std::runtime_error(
            std::string("Invalid .cypk manifest: '") + field +
            "' cannot be negative!"
        );
    }

    return value.get<std::uint64_t>();
}

} // namespace 

CyphPackage read_cypk_package(const std::string& filepath) {
    auto bytes = read_file_bytes(filepath);

    if (bytes.size() < header_size) {
        throw std::runtime_error("Invalid .cypk file: too small header");
    }

    // hardcoded .cypk file extension, yeah
    if (bytes[0] != 'C' || bytes[1] != 'Y' || bytes[2] != 'P' || bytes[3] != 'K') {
        throw std::runtime_error("Invalid .cypk file: wrong magic");
    }

    const auto version = read_u16_le(bytes, 4);
    if (version != supported_version) {
        throw std::runtime_error(
            "Unsupported .cypk version " + std::to_string(version)
        );
    }

    const auto manifest_size = static_cast<std::size_t>(read_u32_le(bytes, 6));
    if (manifest_size > bytes.size() - header_size) {
        throw std::runtime_error("Invalid .cypk file: manifest too short");
    }

    const std::size_t payload_offset = header_size + manifest_size;
    const std::string manifest_text(
        /* reinterpret_cast converts between types by telling the compiler 
        to treat an expression's existing binary bit pattern as a 
        different type */
        reinterpret_cast<const char*>(bytes.data() + header_size),
        manifest_size
    );

    const auto manifest = nlohmann::json::parse(manifest_text);
    if (!manifest.is_object()) {
        throw std::runtime_error("Invalid .cypk manifest: root must be an object");
    }

    CyphPackage package{};
    package.name = manifest.at("name").get<std::string>();
    package.engine_version =
        manifest.at("engine_version").get<std::string>();

    const auto build_number = read_unsigned(
        manifest.at("build_number"),
        "build_number"
    );
    if (build_number > std::numeric_limits<std::uint32_t>::max()) {
        throw std::runtime_error(
            "Invalid .cypk manifest: build number too big."
        );
    }
    package.build_number = static_cast<std::uint32_t>(build_number);

    //assets
    const auto& assets = manifest.at("assets");
    if (!assets.is_array()) {
        throw std::runtime_error(
            "Invalid .cypk manifest: 'assets' must be an array"
        );
    }

    const auto payload_size = bytes.size() - payload_offset;

    for (const auto& entry : assets){
        if (!entry.is_object()){
            throw std::runtime_error(
                "Invalid .cypk manifest: each asset must be an object."
            );
        }
        CyphAsset asset;

        asset.path = entry.at("path").get<std::string>();
        asset.type = entry.at("type").get<std::string>();
        asset.offset = read_unsigned(entry.at("offset"), "offset");
        asset.size = read_unsigned(entry.at("size"), "size");

        if (asset.path.empty()){
            throw std::runtime_error(
                "Invalid .cypk manifest: asset path cannot be empty."
            );
        }

        if (asset.offset > payload_size || 
            asset.size > payload_size - asset.offset) {
                throw std::runtime_error(
                    "Invalid .cypk manifest: asset range is outside the payload"
            );
        }

        package.assets.push_back(std::move(asset));
    }

    package.file_bytes = std::move(bytes);
    package.payload_offset = payload_offset;
    package.payload_size = payload_size;
    return package;
}

std::vector<std::uint8_t> read_cypk_package(
    const CyphPackage& package,
    const CyphAsset& asset
){
    if (asset.offset > package.payload_size || 
        asset.size > package.payload_size - asset.offset ||
        package.payload_offset > package.file_bytes.size()){
        throw std::runtime_error("Asset is outside the package payload");
    } 

    const auto start = package.payload_offset + asset.offset;
    const auto end = start + asset.size;

    if (end > package.file_bytes.size()){
        throw std::runtime_error(
            "Asset range is outside the package file"
        );
    }
    
    return{
        package.file_bytes.begin() + static_cast<std::ptrdiff_t>(start),
        package.file_bytes.begin() + static_cast<std::ptrdiff_t>(end)
    };
}

void write_cypk_package(
    const CyphPackage& package,
    const CyphAsset& asset,
    const std::filesystem::path& output_path
){
    // get raw data with vector
    const std::vector<std::uint8_t> data = read_cypk_package(package, asset);

    if (output_path.has_parent_path()){
        std::filesystem::create_directories(output_path.parent_path());
    }

    // opening file as a binary
    std::ofstream out_file(output_path, std::ios::binary);
    if (!out_file.is_open()) {
        throw std::runtime_error("Failed to open file " + output_path.string());
    }

    if (!data.empty()){
        out_file.write(
            reinterpret_cast<const char*>(data.data()),
            static_cast<std::streamsize>(data.size())
        );
    }

    if (!out_file) {
        throw std::runtime_error("Cannot write into the file " + output_path.string());
    }
}

} // namespace ceng

