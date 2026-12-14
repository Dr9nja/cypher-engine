#ifndef CENG_CI_BUILD

#include "Updater.hpp"

#include <nlohmann/json.hpp>
#include <curl/curl.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#else
#include <unistd.h>
#endif

namespace ceng {
namespace {

constexpr const char* release_api =
    "https://api.github.com/repos/Dr9nja/cypher-engine/releases/latest";

struct DownloadProgress{
    std::uint64_t downloaded{};
    std::uint64_t total{};
};

}
}