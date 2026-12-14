#include "Updater.hpp"

#include <nlohmann/json.hpp>
#include <curl/curl.h>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

#ifdef _WIN32
#include <windows.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#include <vector>
#else
#include <unistd.h>
#endif

namespace ceng {
namespace {

constexpr const char* release_api =
    "https://api.github.com/repos/Dr9nja/cypher-engine/releases/latest";

struct DownloadProgress{
    std::uint64_t downloaded = 0;
    std::uint64_t total = 0;
};

}
}