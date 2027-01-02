#include "cli/CLI.hpp"
#include "cli/Ansi.hpp"

#include "core/CyphPackage.hpp"
#include "core/ReadFile.hpp"
#include "core/ExecutablePath.hpp"
#include "cli/Updater.hpp"

#ifndef CENG_CI_BUILD
#include "studio/Studio.hpp"
#endif

#include <algorithm>
#include <array>
#include <cctype>
#include <exception>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <string>

#include <sstream>
#include <vector>

//runner
#if defined(__APPLE__) || defined(__linux__)
#include <cerrno>
#include <cstring>
#include <spawn.h>
#include <sys/wait.h>

#ifdef __APPLE__
#include <crt_externs.h>
#else
extern char **environ;
#endif
#endif

namespace ceng {
namespace {

bool has_cypk_extension(const std::string& filepath) {
    std::string extension = 
        std::filesystem::path(filepath).extension().string();

    std::transform(
        extension.begin(),
        extension.end(),
        extension.begin(),
        //use lambda expression  
        [](unsigned char character) {
            return static_cast<char>(std::tolower(character));
        }
    );

    return extension == ".cypk";
}

int read_file(const std::string& filepath, const std::string& key) {
    try {
        if (has_cypk_extension(filepath)) {
            CyphPackage package = read_cypk_package(filepath);

            std::cout << "Opened package: " << filepath << "\n";
            std::cout << "Name: " << package.name << "\n";
            std::cout << "Engine version " << package.engine_version << "\n";
            std::cout << "Build number " << package.build_number << "\n";
            std::cout << "Assets: " << package.assets.size() << "\n";

            for (const CyphAsset& asset : package.assets) {
                std::cout << " " << asset.path
                          << " (" << asset.type << ", "
                          << asset.size << " bytes)\n";
            }

        }else{
            auto bytes = read_file_bytes(filepath);

            auto bytes_size = bytes.size();
            double kilobytes = bytes_size / 1024.0;

            std::cout << "Opened: " << filepath << " (" << bytes_size << " bytes) (" << std::fixed << std::setprecision(2) << kilobytes << " KiB)\n";
            std::cout << "Key provided: " << (key.empty() ? "no" : "yes") << "\n";
        }
        
        return 0;

    } catch (const std::exception& error) {
        std::cerr << ansi::red_text(
                         std::string("Error! ") + error.what()
                     )
                  << "\n";
        return 1;
    }
}

int read_command(int argc, char* argv[]) {
    std::string filepath;
    std::string key;

    for (int index = 2; index < argc; ++index) {
        const std::string argument = argv[index];

        if (argument == "-file" && index + 1 < argc) {
            filepath = argv[++index];
        } else if (argument == "-key" && index + 1 < argc) {
            key = argv[++index];
        }
    }

    if (filepath.empty()) {
        std::cerr << "Error! Missing -file <path>\n";
        return 1;
    }

    return read_file(filepath, key);
}

int new_command(int argc, char* argv[]){
    if (argc != 3){
        std::cerr << "Usage: ceng new <name>\n";
        return 1;
    }

    bool created = false;

    try{
        const std::filesystem::path project_path(argv[2]);
        const std::filesystem::path template_path =
            std::filesystem::path(executable_path()).parent_path()
            / "templates" / "basic";

        if (project_path.empty() ||
            project_path != project_path.filename() ||
            project_path == "." ||
            project_path == "..") {
            std::cerr << "Project name must be a single folder name\n";
            return 1;
        }

        if (!std::filesystem::is_regular_file(template_path / "ui.xml") ||
            !std::filesystem::is_regular_file(template_path / "ui.css") ||
            !std::filesystem::is_regular_file(template_path / "main.lua")) {
            std::cerr << "Template files not found in " << template_path << "\n";
            return 1;
        }

        if (!std::filesystem::create_directory(project_path)) {
            std::cerr << "Project folder already exists: " << project_path << "\n";
            return 1;
        }

        created = true;

        std::filesystem::copy_file(
            template_path / "ui.xml", project_path / "ui.xml"
        );
        std::filesystem::copy_file(
            template_path / "ui.css", project_path / "ui.css"
        );
        std::filesystem::copy_file(
            template_path / "main.lua", project_path / "main.lua"
        );

        std::cout << "Created project: " << project_path << "\n";
        return 0;
    } catch (const std::exception& error){
        std::cerr << "Cannot create project: " << error.what() << "\n";

        if (created){
            std::cerr << "The project folder may be incomplete\n";
        }

        return 1;
    }
}

void cleanup_build_directory(
    const std::filesystem::path& directory,
    const std::array<const char*, 4>& filenames
){
    namespace fs = std::filesystem;
    std::error_code error;

    for (const char* filename : filenames){
        fs::remove(directory / filename, error);
        if (error){
            std::cerr << "Cannot clean build directory " << directory
                      << ": " << error.message() << "\n";
            return;
        }
    }

    fs::remove(directory, error);
    if (error){
        std::cerr << "Cannot clean build directory " << directory
                  << ": " << error.message() << "\n";
    }
}

int build_command(int argc, char* argv[]){
    if (argc > 3){
        std::cerr << "Usage: ceng build [project-folder]\n";
        return 1;
    }

    try {
        namespace fs = std::filesystem;

        const fs::path project = argc == 3 ? fs::path(argv[2]) : fs::current_path();
        const fs::path output = project / "build" / "ceng-app";
        const fs::path staging = output.parent_path() / ".ceng-app-staging";
        const fs::path previous = output.parent_path() / ".ceng-app-previous";

#ifdef _WIN32
        const char* runner_name = "ceng-ui-runner.exe";
#else
        const char* runner_name = "ceng-ui-runner";
#endif
        const std::array<const char*, 4> filenames = {
            "ui.xml", "ui.css", "main.lua", runner_name
        };

        const fs::path runner =
            fs::path(executable_path()).parent_path() / runner_name;

        for (const char* filename : {"ui.xml", "ui.css", "main.lua"}){
            if (!fs::is_regular_file(project / filename)){
                std::cerr << "Missing project file: " << project / filename << "\n";
                return 1;
            }
        }

        if (!fs::is_regular_file(runner)){
            std::cerr << "Runner not found: " << runner << "\n";
            return 1;
        }

        if (fs::exists(fs::symlink_status(previous))){
            std::cerr << "Previous build backup exists: " << previous
                      << "\nResolve it before building again.\n";
            return 1;
        }

        const bool has_previous = fs::exists(fs::symlink_status(output));
        if (has_previous){
            if (!fs::is_directory(fs::symlink_status(output))){
                std::cerr << "Build output is not a directory: " << output << "\n";
                return 1;
            }

            for (const fs::directory_entry& entry : fs::directory_iterator(output)){
                const bool managed = std::any_of(
                    filenames.begin(), filenames.end(),
                    [&](const char* filename){ return entry.path().filename() == filename; }
                );
                if (!managed || !fs::is_regular_file(entry.symlink_status())){
                    std::cerr << "Unexpected file in build output: " << entry.path()
                              << "\nMove it before building again.\n";
                    return 1;
                }
            }
        }

        fs::create_directories(output.parent_path());
        if (!fs::create_directory(staging)){
            std::cerr << "Build staging directory already exists: " << staging
                      << "\nResolve it before building again.\n";
            return 1;
        }

        bool moved_previous = false;
        try {
            for (const char* filename : {"ui.xml", "ui.css", "main.lua"}){
                fs::copy_file(project / filename, staging / filename);
            }
            fs::copy_file(runner, staging / runner_name);

            if (has_previous){
                fs::rename(output, previous);
                moved_previous = true;
            }
            fs::rename(staging, output);
        } catch (const fs::filesystem_error&){
            if (moved_previous){
                std::error_code error;
                fs::rename(previous, output, error);
                if (error){
                    std::cerr << "Cannot restore previous build: " << error.message()
                              << "\nPrevious build remains at " << previous << "\n";
                }
            }
            cleanup_build_directory(staging, filenames);
            throw;
        }

        if (moved_previous){
            cleanup_build_directory(previous, filenames);
        }

        std::cout << "Built project in: " << output << "\n";
        return 0;
    } catch (const std::exception& error){
        std::cerr << "Cannot build project: " << error.what() << "\n";
        return 1;
    }
}

} // namespace

int run_shell() {
    std::cout << "Cypher Engine text interface shell\n";
    std::cout << "Type 'help' or 'exit' to quit.\n";

    std::string line;

    while (true) {
        std::cout << "ceng> " <<std::flush;

        if (!std::getline(std::cin, line)) {
            break;
        }
        if (line == "exit" || line == "quit") {
            break;
        }
        if (line == "help") {
            std::cout << usage << "\n";
            continue;
        }
        if (line.empty()) {
            continue;
        }

        std::istringstream input(line);
        std::vector<std::string> arguments;
        std::string argument;

        while (input >> argument) {
            arguments.push_back(argument);
        }
        if (arguments.empty()) {
            continue;
        }
        if (arguments[0] == "--shell" || arguments[0] == "-s") {
            std::cerr << "Shell mode is already active!\n";
            continue;
        }

        std::vector<char*> argv;
        argv.reserve(arguments.size() + 1);
        argv.push_back(const_cast<char*>("ceng"));

        for (std::string& shell_argument : arguments) {
            argv.push_back(shell_argument.data());
        }

        run_cli(static_cast<int>(argv.size()), argv.data());
    }
    return 0;
}

int run_command(int argc, char* argv[]){
    if (argc > 3){
        std::cerr << "Usage: ceng run [project-folder]\n";
        return 1;
    }

#if defined(__APPLE__) || defined(__linux__)
    try {
        namespace fs = std::filesystem;

        const fs::path project =
            argc == 3 ? fs::path(argv[2]) : fs::current_path();
        const fs::path output = fs::absolute(project / "build" / "ceng-app");

        const fs::path runner = output / "ceng-ui-runner";
        const fs::path xml = output / "ui.xml";
        const fs::path css = output / "ui.css";
        const fs::path lua = output / "main.lua";

        for (const auto& file : {runner, xml, css, lua}){
            if (!fs::is_regular_file(file)){
                std::cerr << "Missing build file: " << file << "\nMaybe try ceng build first?\n";
                return 1;
            }
        }

        std::string runner_arg = runner.string();
        std::string xml_arg = xml.string();
        std::string css_arg = css.string();
        std::string lua_arg = lua.string();

        char* args[] = {
            runner_arg.data(), xml_arg.data(),
            css_arg.data(), lua_arg.data(), nullptr
        };
#ifdef __APPLE__
        char** environment = *_NSGetEnviron();
#else
        char** environment = environ;
#endif
        //Darwin specific
        pid_t pid;
        int error = posix_spawn(
            &pid, runner_arg.c_str(), nullptr, nullptr, args, environment
        );

        if (error != 0){
            std::cerr << "Cannot launch runner: " << std::strerror(error) << "\n";
            return 1;
        }

        int status;

        while (waitpid(pid, &status, 0) == -1){
            if (errno != EINTR){
                std::cerr << "Cannot wait for runner: " << std::strerror(errno) << "\n";
                return 1;
            }
        }

        if (WIFEXITED(status)){
            return WEXITSTATUS(status);
        }
        if (WIFSIGNALED(status)){
            std::cerr << "Runner terminated by signal " << WTERMSIG(status) << "\n";
            return 128 + WTERMSIG(status);
        }

        std::cerr << "Runner quit unexpectedly\n";
        return 1;
    }catch (const std::exception& error){
        std::cerr << "Cannot run project: " << error.what() << "\n";
        return 1;
    }
#else
    //wip
    std::cerr << "ceng run is not supported on this platform yet\n";
    return 1;
#endif
}

int run_cli(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << ansi::green << logo << ansi::reset << usage;
        return 0;
    }

    const std::string command = argv[1];

    if (command == "--version" || command == "-v") {
        std::cout << ceng::print_line(ceng::usage, 3) << "\n";
        return 0;
    }

    if (command == "--shell" || command == "-s") {
        return run_shell();
    }

    if (command == "new") {
        return new_command(argc, argv);
    }

    if (command == "build") {
        return build_command(argc, argv);
    }

    if (command == "run") {
        return run_command(argc, argv);
    }

    if (command == "read") {
        return read_command(argc, argv);
    }

    #ifdef CENG_CI_BUILD
    if (command == "studio") {
        std::cerr << "Studio is unavailable in CI builds\n";
        return 1;
    }
    if (command == "update") {
        std::cerr << "Updates are unavailable in CI builds\n";
        return 1;
    }
    if (command == "downgrade") {
        std::cerr << "Downgrades are unavailable in CI builds\n";
        return 1;
    }
    #else
        if (command == "studio") {
            return run_editor();
        }
        if (command == "update") {
            return update_ceng(argc, argv);
        }
        if (command == "downgrade") {
            return downgrade_ceng(argc, argv);
        }
    #endif

    std::cerr << "Error! Unknown command: " << command << "\n";
    return 1;
}

} // ceng