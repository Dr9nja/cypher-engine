#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace ceng {

struct CyphAsset {
    std::string path;
    std::string type;
    std::uint64_t offset;
    std::uint64_t size;
};

}