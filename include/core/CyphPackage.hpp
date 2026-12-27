#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <filesystem>

namespace ceng {

struct CyphAsset {
    std::string path;
    std::string type;
    std::uint64_t offset{};
    std::uint64_t size{};
};

struct CyphPackage
{
    std::string name;
    std::string engine_version;
    std::uint32_t build_number{};
    std::vector<CyphAsset> assets;

    // retained so asset is readable after parsing the manifest
    std::vector<std::uint8_t> file_bytes;
    std::uint64_t payload_offset{};
    std::uint64_t payload_size{};
};

CyphPackage read_cypk_package(const std::string& filepath);

std::vector<std::uint8_t> read_cypk_package(
    const CyphPackage& package,
    const CyphAsset& asset
);

void write_cypk_asset(
    const CyphPackage& package,
    const CyphAsset& asset,
    const std::filesystem::path& path
);

}