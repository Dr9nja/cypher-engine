#pragma once

#include <string_view>

#ifdef _WIN32
#define CENG_PLATFORM "Windows"
#elif defined(__APPLE__)
#define CENG_PLATFORM "macOS"
#elif defined(__linux__)
#define CENG_PLATFORM "Linux"
#else
#define CENG_PLATFORM "Unknown"
#endif

inline constexpr std::string_view logo =
    "\n"
    "       ########\n"
    "     ############%\n"
    "  %#################\n"
    " ######## ############\n"
    "%######%   #### ######%\n"
    " ####     %####   ######\n"
    "        #######    ######%\n"
    "     %#########      ######\n"
    "   %###########      ######\n"
    "  ######%  ####    %#####%\n"
    "   ###%    ####   #####%\n"
    "           #### %#####%\n"
    "           ##########\n"
    "           ########%\n"
    "           #######\n"
    "           #####\n"
    "\n";

namespace ceng {

#ifndef CENG_RELEASE_CHANNEL
#define CENG_RELEASE_CHANNEL "stable"
#endif

inline constexpr std::string_view usage =
    "Cypher Engine CLI\n"
    "------------------\n"
    "ceng v" CENG_VERSION "-" CENG_RELEASE_CHANNEL " (" CENG_PLATFORM ")\n"
    "Usage examples:\n"
    "ceng read -file <path> [-key <hex>]\n"
    "ceng --version\n\n"
    "GUI:\n"
    "ceng studio\n\n"
    "Maintenance:\n"
    "ceng update";

// read second line so no need to declare version somewhere else
inline std::string_view third_line(std::string_view text) {
    const std::size_t first_newline = text.find('\n');
    if (first_newline == std::string_view::npos) {
        return {};
    }

    const std::size_t second_newline =
        text.find('\n', first_newline + 1);
    if (second_newline == std::string_view::npos) {
        return {};
    }

    const std::size_t third_start = second_newline + 1;
    const std::size_t third_end = text.find('\n', third_start);
    return text.substr(
        third_start,
        third_end == std::string_view::npos
            ? text.size() - third_start
            : third_end - third_start
    );
}

int run_cli(int argc, char* argv[]);

}