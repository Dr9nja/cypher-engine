#include "CLI.hpp"
#include "Ansi.hpp"

#include "CyphPackage.hpp"
#include "ReadFile.hpp"
#include "Updater.hpp"

#ifndef CENG_CI_BUILD
#include <SDL3/SDL.h>
#endif

#include <algorithm>
#include <cctype>
#include <exception>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <string>

#include <sstream>
#include <vector>

namespace ceng {
namespace {

#ifndef CENG_CI_BUILD
int run_editor() {
    if (!SDL_Init(SDL_INIT_VIDEO)){
            std::cerr << "Error! SDL_Init failed: " << SDL_GetError() << "\n";
            return 1;
    }
    SDL_Window* window = SDL_CreateWindow(
         "Cypher Studio", 960, 540, SDL_WINDOW_RESIZABLE
    );
    if (window == nullptr){
        std::cerr << "Error! SDL_CreateWindow failed: " << SDL_GetError() << "\n";
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);
    if (renderer == nullptr) {
        std::cerr << "Error! SDL_CreateRenderer failed: " << SDL_GetError() << "\n";
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    bool running = true;
    SDL_Event event;

    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT ||
                event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
                running = false;
                break;
            }
        }

        if (!running) {
            break;
        }

        if (!SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255) ||
            !SDL_RenderClear(renderer) ||
            !SDL_RenderPresent(renderer)) {
            std::cerr << "Error! SDL rendering failed: " << SDL_GetError() << "\n";
            SDL_DestroyRenderer(renderer);
            SDL_DestroyWindow(window);
            SDL_Quit();
            return 1;
        }

        SDL_Delay(16);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
#endif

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

    std::cerr << "Error! Unknown command: " 
              << command << "\n";
    std::cout << usage << "\n";
    return 1;
}

} // ceng