#include <iostream>

#ifndef CENG_CI_BUILD

#include "Updater.hpp"

#include <nlohmann/json.hpp>
#include <curl/curl.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>
#include <array>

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


std::filesystem::path backup_path(
    const std::filesystem::path& executable
){
    return std::filesystem::path(executable.string() + ".backup");
}

std::filesystem::path backup_metadata_path(
    const std::filesystem::path& executable
){
    return std::filesystem::path(executable.string() + "backup.json");
}

void write_backup_metadata(
    const std::filesystem::path& executable,
    const std::string& version
){
    nlohmann::json metadata{
        {"version", version}
    };

    std::ofstream output(  
        backup_metadata_path(executable),
        std::ios::trunc
    );

    if (!output) {
        std::runtime_error("Cannot write backup metadata");
    }

    output << metadata.dump(2);
}

nlohmann::json read_backup_metadata(
    const std::filesystem::path& executable
) {
    std::ifstream input(backup_metadata_path(executable));

    if (!input){
        throw std::runtime_error("Backup metadata is missing");
    }

    nlohmann::json metadata;
    input >> metadata;
    return metadata;
}

void create_backup(const std::filesystem::path& executable) {
    std::error_code error;

    std::filesystem::copy_file(
        executable,
        backup_path(executable),
        std::filesystem::copy_options::overwrite_existing,
        error
    );

    if (error) {
        throw std::runtime_error(
            "Can't create executable backup: " + error.message()
        );
    }

#ifdef CENG_VERSION
    write_backup_metadata(executable, CENG_VERSION);
#else
    write_backup_metadata(executable, "unknown");
#endif
}

std::string release_description(const nlohmann::json& release) {
    if (!release.contains("body") || release["body"].is_null()) {
        return "No description";
    }

    std::istringstream input(release["body"].get<std::string>());
    std::string line;

    while (std::getline(input, line)) {
        const std::size_t first = line.find_first_not_of(" \t\r");
        if (first == std::string::npos) {
            continue;
        }

        const std::size_t last = line.find_last_not_of(" \t\r");
        line = line.substr(first, last - first + 1);

        if (!line.empty() && line.front() != "#"){
            return line;
        }
    }

    return "No description";
}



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

    constexpr std::uint64_t mib = 1024 * 1024;

    if (downloaded >= mib || total >= mib) {
        std::cout << "] "
                  << downloaded / mib << "."
                  << (downloaded % mib) * 10 / mib << "MiB/"
                  << total / mib << "."
                  << (total % mib) * 10 / mib << "MiB"
                  << std::flush;
    } else {
        std::cout << "] "
                  << downloaded / 1024 << "KiB/"
                  << total / 1024 << "KiB"
                  << std::flush;
    }
}

//the download progress
int curl_progress(
    void* destination,
    curl_off_t total,
    curl_off_t downloaded,
    curl_off_t,
    curl_off_t
){
    auto* progress = static_cast<DownloadProgress*>(destination);
    //go to the pointer object and check it
    progress->downloaded = 
        downloaded > 0 ? static_cast<std::uint64_t>(downloaded) : 0;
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
    buffer[length] = '\0';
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

std::string asset_download_url(const nlohmann::json& release) {
    const std::string wanted_asset = executable_asset_name();

    for (const auto& asset : release.at("assets")) {
        if (asset.at("name").get<std::string>() == wanted_asset) {
            return asset.at("browser_download_url").get<std::string>();
        }
    }

    throw std::runtime_error(
        "Release does not contain asset: " + wanted_asset
    );
}

bool install_download(
    const std::filesystem::path& downloaded,
    const std::filesystem::path& executable
) {
#ifdef _WIN32 
    std::filesystem::path old_executable = executable;
    old_executable += L".old";
    
    std::error_code ignored;
    std::filesystem::remove(old_executable, ignored);

    if (!MoveFileExW(
            executable.c_str(),
            old_executable.c_str(),
            MOVEFILE_REPLACE_EXISTING
        )){
        return false;
    }

    if (!MoveFileExW(
            downloaded.c_str(),
            executable.c_str(),
            MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH
        )) {
        MoveFileExW(
            old_executable.c_str(),
            executable.c_str(),
            MOVEFILE_REPLACE_EXISTING
        );
        return false;
    }

    MoveFileExW(
        old_executable.c_str(),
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

int install_release(const nlohmann::json& release) {
    const std::string selected_version = 
        release.at("tag_name").get<std::string>>();

    const std::filesystem::path executable = executable_path();
    const std::filesystem::path downloaded = 
        executable.string() + ".download";

    create_backup(executable);

    std::cout << "Updating " << selected_version << "... \n";

    const DownloadProgress progress = 
        download_file(asset_download_url(release), downloaded);

    if (std::filesystem::file_size(downloaded) == 0) {
        throw std::runtime_error("Downloaded executable is empty");
    }

    if (!install_download(downloaded, executable)) {
        throw std::runtime_error("Cannot replace the running executable");
    }

    std::cout << "Updated to " << selected_version << "\n";

#ifdef _WIN32
    std::cout << "Restart ceng to use new version.\n";
#endif 

    return 0;
}

std::string normalize_version(const std::string& version) {
    std::string normalized =
        version.starts_with("v") ? version.substr(1) : version;

    const std::size_t channel_separator =
        normalized.find('-');
    if (channel_separator != std::string::npos) {
        normalized.resize(channel_separator);
    }

    return normalized;
}

int release_channel_rank(const std::string& channel) {
    if (channel == "nightly") return 0;
    if (channel == "alpha") return 1;
    if (channel == "beta") return 2;
    if (channel == "rc") return 3;
    if (channel == "stable") return 4;
    return -1;
}

std::string release_channel(const std::string& version) {
    for (const char* channel :
         {"nightly", "alpha", "beta", "rc", "stable"}) {
        if (version.find(channel) != std::string::npos) {
            return channel;
        }
    }
    return "stable";
}

bool is_allowed_update(const std::string& installed_channel, const std::string& latest_channel) {
    const int installed_rank = release_channel_rank(installed_channel);
    const int latest_rank = release_channel_rank(latest_channel);
    return installed_rank >= 0 &&
           latest_rank >= 0 &&
           latest_rank >= installed_rank;
}

} // namespace

int update_ceng() {
    try {
        bool select_prerelease = false;

        for (int index = 2; index < argc; ++index) {
            const std::string argument == argv[index];

            if (argument == "-nightly" ||
                argument == "-alpha" ||
                argument == "-beta" ||
                argument == "-rc") {
                select_prerelease = true;
            }
        }

        if (select_prerelease) {
            const nlohmann::json release = nlohmann::json::parse(get_url(release_api));

            std::vector<nlohmann::json> prereleases;

            for (const auto& release : release) {
                if (release.contains("draft") && release["draft"].get<bool>()) {
                    continue;
                }

                if (!release.contains("prerelease") || !release["prerelease"].get<bool>()) {
                    continue;
                }

                const std::string version = 
                    release.at("tag_name").get<std::string>();
                const std::string channel = release_channel(version);

                if (channel == "nightly" ||
                    channel == "alpha" ||
                    channel == "beta" ||
                    channel == "rc") {
                    prereleases.push_back(release);
                }
            }
            if (prereleases.empty()) {
                std::cout << "No pre-releases are availavle.\n";
                return 0;
            }

            std::cout << "Available pre-releases:\n";

            for (std::size_t index = 0; index < prereleases.size(); ++index){
                const nlohmann::json& release = prereleases[index];
                const std::string version = release.at("tag_name").get<std::string>();

                std::string description = "No description";

                if (release.contains("body") && !release["body"].is_null()){
                    std::string body = release["body"].get<std::string>>();
                    
                    std::istringstream lines(body);
                    std::string line;

                    while (std::getline(lines,line)){
                        const std::size_t first = line.find_first_not_of( "\t\r");

                        if (first == std::string::npos) {
                            continue;
                        }

                        const std::size_t last = line.find_last_not_of( "\t\r");
                        
                        line = line.substr(first, last - first + 1);

                        if (!line.empty() && line.front() != '#') {
                            description = line;
                            break;
                        }
                    }
                }
                
                std::cout << (index + 1) << ") " << version << " - " << description << "\n";
                
            }

            std::cout << "0) Cancel\n";
            std::cout << "Select a pre-release " << std::flush;

            std::string selection;
            if (!std::getline(std::cin, selection)) {
                return 0;
            }
            if (selection == "0"){
                return 0;
            }

            std::size_t selected_index;

            
        }

        
        const std::string latest_version = release.at("tag_name").get<std::string>();

#ifdef CENG_VERSION
        if (normalize_version(latest_version) == CENG_VERSION) {
            std::cout << "Version " << CENG_VERSION << " is up to date! \n";
            return 0;
        }
#endif

        const std::string latest_channel =
            release_channel(latest_version);

#ifdef CENG_RELEASE_CHANNEL
        if (!is_allowed_update(CENG_RELEASE_CHANNEL, latest_channel)) {
            std::cout << "Update blocked: "
                      << CENG_RELEASE_CHANNEL
                      << " channel does not accept "
                      << latest_channel
                      << " releases\n";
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

        if (std::filesystem::file_size(downloaded) == 0) {
            throw std::runtime_error("Downloaded executable is empty");
        }

        if (!install_download(downloaded, executable)) {
            throw std::runtime_error("Could not replace the running executable");
        }

        constexpr std::uint64_t mib = 1024 * 1024;

        std::cout << "Updated to " << latest_version << " (";
        if (progress.downloaded >= mib || progress.total >= mib) {
            std::cout << progress.downloaded / mib << "."
                      << (progress.downloaded % mib) * 10 / mib << "MiB/"
                      << progress.total / mib << "."
                      << (progress.total % mib) * 10 / mib << "MiB";
        } else {
            std::cout << progress.downloaded / 1024 << "KiB/"
                      << progress.total / 1024 << "KiB";
        }
        std::cout << ")\n";

#ifdef _WIN32 
        std::cout << "Restart ceng to use new version.\n";
#endif
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Error! " << error.what() << "\n";
        return 1;
    }
    
}

int downgrade_ceng(int argc, char* argv[]) {
    try {
        bool use_local_backup = false;

        for (int index = 2; index < argc; ++index) {
            if (std::string(argv[index]) == "-local") {
                use_local_backup = true;
            }
        }

        const std::filesystem::path executable = executable_path();
        const std::filesystem::path backup = backup_path(executable);

        if (use_local_backup) {
            if (!std::filesystem::is_regular_file(backup)) {
                std::cout << "No local backup available.\n";
                return 0;
            }

            nlohmann::json metadata = read_backup_metadata(executable);

            const std::filesystem::path temporary = executable.string() + ".current";

            std::error_code error;

            std::filesystem::rename(executable,temporary,error);

            if (error) {
                throw std::runtime_error("Cannot preserve the current executable");
            }

            std::filesystem::rename(backup,executable,error);

            if (error) {
                std::filesystem::rename(temporary,executable,error);
                throw std::runtime_error(
                    "Could not restore the local backup"
                );
            }

            std::filesystem::rename(temporary,backup,error);

            if (error) {
                throw std::runtime_error(
                    "Cannot save the current executable as backup"
                );
            }
#ifdef CENG_VERSION
            write_backup_metadata(executable, CENG_VERSION);
#else
            write_backup_metadata(executable, "unknown");
#endif
            std::cout << "Local version restored.\n";
            std::cout << "Restart ceng to use the restored version.\n";
            return 0;
        }
        char executable_name[] = "ceng";
        char update_name[] = "update";
        char stable_flag[] = "-stable";
        char* arguments[] = {executable_name, update_name, stable_flag};

        return update_ceng(3,arguments);
    }catch (const std::exception& error) {
        std::cerr << "Error! " << error.what() << "\n";
        return 1;
    }
}

} // namespace ceng

#else // if its vitualized

namespace ceng {
    
    int update_ceng(int, char*[]) {
    std::cerr << "Updates are unavailable in CI builds\n";
    return 1;
}

    int downgrade_ceng(int, char*[]) {
        std::cerr << "Downgrades are unavailable in CI builds\n";
        return 1;
    }
}
#endif
