#include "core/ExecutablePath.hpp"

#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#else
#include <unistd.h>
#endif

namespace ceng {

std::string executable_path() {
#ifdef _WIN32
    wchar_t buffer[MAX_PATH]{};
    const DWORD length =
        GetModuleFileNameW(nullptr, buffer, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) {
        throw std::runtime_error("Cannot locate the executable");
    }
    const std::wstring wide(buffer, length);
    return std::filesystem::path(wide).string();
#elif defined(__APPLE__)
    std::uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    std::vector<char> buffer(size);
    if (_NSGetExecutablePath(buffer.data(), &size) != 0){
        throw std::runtime_error("Cannot locate the executable");
    }
    return std::filesystem::canonical(buffer.data()).string();
#else
    char buffer[4096]{};
    //ssize_t signed, meaning supports negative numbs
    const ssize_t length = 
        readlink("/proc/self/exe", buffer, sizeof(buffer) - 1);
    if (length <= 0) {
        throw std::runtime_error("Cannot locate the executable");
    }
    buffer[length] = '\0';
    return std::filesystem::canonical(buffer).string();
#endif
}

}