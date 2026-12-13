#include <fstream>
#include <iostream>
#include <string>
#include <exception>
#include <iomanip>

#include <ReadFile.hpp> // to move code to another file
#include <SDL3/SDL.h>

using namespace std;

/* char* acts as a pointer (character pointer)
that holds command-line arguments passed to
the program when executed. */

int main(int argc, char* argv[]){
    if (argc < 2) { // we are cheching if count less than 2
        cout << "Cypher Engine CLI\n" << "Usage: ceng read -file <path> [-key <hex>]\n";
        return 0; // 0 to indicate successful execution
    }

    string command = argv[1];

    if (command == "--version" || command == "-v") {
        cout << "ceng v0.1.1 \n";
    }

    if (command == "run") {
        if (!SDL_Init(SDL_INIT_VIDEO)){
            cerr << "Error! SDL_Init failed: " << SDL_GetError() << "\n";
            return 1;
        }
        SDL_Window* window = SDL_CreateWindow(
            "Cypher Studio", 960, 540, SDL_WINDOW_RESIZABLE
        );
        if (window == nullptr){
            cerr << "Error! SDL_CreateWindow failed: " << SDL_GetError() << "\n";
            SDL_Quit();
            return 1;
        }

        SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);
        if (renderer == nullptr) {
            cerr << "Error! SDL_CreateRenderer failed: " << SDL_GetError() << "\n";
            SDL_DestroyWindow(window);
            SDL_Quit();
            return 1;
        }

        bool running = true;
        SDL_Event event;

        while (running) {
            while (SDL_PollEvent(&event)) {
                if (event.type == SDL_EVENT_QUIT) {
                    running = false;
                }
            }

            if (!SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255) ||
                !SDL_RenderClear(renderer) ||
                !SDL_RenderPresent(renderer)) {
                cerr << "Error! SDL rendering failed: " << SDL_GetError() << "\n";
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

    if (command == "read") { //simple .cyph package file reader
        string filePath;
        string key;

        for (int i = 2; i < argc; ++i){
            string arg = argv[i];
            if (arg == "-file" && i + 1 < argc) {
                filePath = argv[++i];
            }else if (arg == "-key" && i + 1 < argc) {
                key = argv[++i];
            }
        }

        /* error fallback
        cerr = error stream that works even if 
        program freezed or crashed */

        if (filePath.empty()) {
            cerr << "Error! Missing -file <path>\n";
            return 1; // 1 to indicate error
        }

        // checks if the file exists and it can be opened

        try {

            auto bytes = read_file_bytes(filePath);

            auto bytes_size = bytes.size();
            double kilobytes = bytes_size / 1024.0;

            cout << "Opened: " << filePath << " (" << bytes_size << " bytes) (" << fixed << setprecision(2) << kilobytes << " KiB)\n";
            cout << "Key provided: " << (key.empty() ? "no" : "yes") << "\n";
        }
        catch (const exception& e) {
            cerr << "Error! " << e.what() << "\n";
            return 1;
        }
    }

    return 0; // 0 to indicate successful execution
    
}