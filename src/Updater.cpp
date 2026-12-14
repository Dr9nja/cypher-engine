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

std::size_t write_string(
    char* data,
    std::size_t size,
    std::size_t count,
    void* destination
) {
    const std::size_t bytes = size * count;
    auto* output = static_cast<std::string*>(destination);
    output->append(data, bytes);
    return bytes;
}

std::size_t write_file(
    char* data,
    std::size_t size,
    std::size_t count,
    void* destination
) {
    const std::size_t bytes = size * count;
    auto* output = static_cast<std::ofstream*>(destination);
    output->write(data, static_cast<std::streamsize>(bytes));
    return output -> good() ? bytes : 0;
}

void show_progress(std::uint64_t downloaded, std::uint64_t total){
    constexpr std::size_t width = 40;
    const std::size_t filled = total == 0 ? 0 :
        static_cast<std::size_t>(downloaded * width / total);
    
    std::cout << "\rUpdating... [";
    for (std::size_t index = 0; index < width; ++index) {
        std::cout << (index < filled ? "=" : " ");
    }

    std::cout << "] "
              << downloaded / 1024 << "KiB/"
              << total / 1024 << "KiB"
              << std::flush;
}

//the download progress
int curl_progress(
    void* destination,
    curl_off_t,
    curl_off_t total,
    curl_off_t donwloaded,
    curl_off_t
){
    auto* progress = static_cast<DownloadProgress*>(destination);
    //go to the pointer object and check it
    progress->downloaded = 
        donwloaded > 0 ? static_cast<std::uint64_t>(donwloaded) : 0;
    progress->total = 
        total > 0 ? static_cast<std::uint64_t>(total) : 0;

    show_progress(progress->downloaded, progress->total);
    
    return 0;
}

std::string get_url(const std::string& url) {
    CURL* curl = curl_easy_init();
    if (!curl) {throw std::runtime_error("Cannot initialize libcurl");}

    std::string response;
    curl_slist* headers = nullptr;

    headers = curl_slist_append(headers, "Accept: application/vnd.github+json");
    headers = curl_slist_append(headers, "User-Agent: cypher-engine-updater");

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_string);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
    
    //start the curl
    const CURLcode result = curl_easy_perform(curl);

    long status = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);

    if (result != CURLE_OK) {
        throw std:: runtime_error(curl_easy_strerror(result));
    }
    if (status < 200 || status >= 300) {
        throw std::runtime_error(
            "GitHub API returned HTTP status " + std::to_string(status)
        );
    }

    return response;
}

//get which asset should updater pick

std::string executable_asset_name() {
#if defined(_WIN32)
#if defined(_M_ARM64)
    return "ceng-windows-arm64.exe";
#else
    return "ceng-windows-amd64.exe";
#endif
#elif defined(__APPLE__)
#if defined(__aarch64__)
    return "ceng-macos-arm64";
#else
    return "ceng-macos-amd64";
#endif
#else
#if defined(__aarch64__)
    return "ceng-linux-arm64";
#else
    return "ceng-linux-amd64";
#endif
#endif
}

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
    buffer[length] = '\0'
    return std::filesystem::canonical(buffer).string();
#endif
}

DownloadProgress download_file(
    const std::string& url,
    const std::filesystem::path& destination
) {
    CURL* curl = curl_easy_init();
    if (!curl) {throw std::runtime_error("Cannot initialize libcurl");}

    std::ofstream output(destination, std::ios::binary | std::ios::trunc);

    if (!output) {
        curl_easy_cleanup(curl);
        throw std::runtime_error("Cannot create temp file: " + destination.string());
    }

    curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "Accept: application/octet-stream");
    headers = curl_slist_append(headers, "User-Agent: cypher-engine-updater");

    DownloadProgress progress;
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_file);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &output);
    curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
    curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, curl_progress);
    curl_easy_setopt(curl, CURLOPT_XFERINFODATA, &progress);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 0L);

    const CURLcode result = curl_easy_perform(curl);

    output.flush();
    output.close();

    long status = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);

    if (result != CURLE_OK) {
        std::error_code ignored;
        std::filesystem::remove(destination, ignored);
        throw std::runtime_error(curl_easy_strerror(result));
    }
    if (status < 200 || status >= 300) {
        throw std::runtime_error("Download returned HTTP status " + std::to_string(status));
    }

    std::cout << "\n";
    return progress;
}

bool install_download(
    const std::filesystem::path& downloaded,
    const std::filesystem::path& executable
) {
#ifdef _WIN32 
    const std::filesystem::path old_executable = 
        executable.string() + L".old"; //workaround with the fact that Windows cannot replace files that are executed now
    
    std::error_code ignored;
    std::filesystem::remove(old_executable, ignored);

    if (!MoveFileExA(
            executable.string().c_str(),
            old_executable.string().c_str(),
            MOVEFILE_REPLACE_EXISTING
        )){
        return false;
    }

    if (!MoveFileExA(
            downloaded.string().c_str(),
            executable.string().c_str(),
            MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH
        )) {
        MoveFileExA(
            old_executable.string().c_str(),
            executable.string().c_str(),
            MOVEFILE_REPLACE_EXISTING
        );
        return false;
    }

    MoveFileExA(
        old_executable.string().c_str(),
        nullptr,
        MOVEFILE_DELAY_UNTIL_REBOOT
    );
    return true;
#else
    std::error_code error;
    std::filesystem::rename(downloaded, executable, error);

    if (!error) {
        std::filesystem::permissions(
            executable,
            std::filesystem::perms::owner_exec |
            std::filesystem::perms::group_exec |
            std::filesystem::perms::others_exec,
            std::filesystem::perm_options::add,
            error
        );
    }
    return !error;
#endif
}
std::string normalize_version(const std::string& version) {
    return version.starts_with("v") ? version.substr(1) : version;
}

} // namespace

int update_ceng() {
    try {
        const nlohmann::json release = nlohmann::json::parse(get_url(release_api));
        const std::string latest_version = release.at("tag_name").get<std::string>();

#ifdef CENG_VERSION
        
        if (normalize_version(latest_version) == CENG_VERSION) {
            std::cout << "Version " << CENG_VERSION << " is up to date! \n";
            return 0;
        }
#endif

        const std::string wanted_asset = executable_asset_name();

        std::string download_url;
        for(const auto& asset : release.at("assets")) {
            if (asset.at("name").get<std::string>() == wanted_asset) {
                download_url = asset.at("browser_download_url").get<std::string>(); break;
            } 
        }

        if (download_url.empty()) {
            throw std::runtime_error("Release does not contain asset " + wanted_asset);
        }

        const std::filesystem::path executable = executable_path();
        const std::filesystem::path downloaded = executable.string() + ".download";

        std::cout << "Updating " << latest_version << "... \n";

        const DownloadProgress progress = download_file(download_url, downloaded);

        if (!install_download(downloaded, executable)) {
            throw std::runtime_error("Could not replace the running executable");
        }

        std::cout << "Updated to " << latest_version;
        std::cout << " (" << progress.downloaded / 1024
                  << "KiB/" << progress.total / 1024
                  << "KiB)\n";

#ifdef _WIN32 
        std::cout << "Restart ceng to use new version."
#endif
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Error! " << error.what() << "\n";
        return 1;
    }
    
}

} // namespace ceng

#else // if its vitualized

namespace ceng {
    
    int update_ceng(){
        std::cerr << "Updates are unavailable in CI builds\n";
        return 1;
    }
}
#endif
