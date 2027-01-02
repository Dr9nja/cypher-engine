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
    "ceng --version or -v\n"
    "ceng --shell or -s\n\n"
    "Runtime:\n"
    "ceng new <name>\n"
    "ceng build [project-folder]\n"
    "ceng run [project-folder] (macOS/Linux)\n\n"
    "GUI:\n"
    "ceng studio\n\n"
    "Maintenance:\n"
    "ceng update [-nightly|-alpha|-beta|-rc|-stable]\n"
    "ceng downgrade [-local]";

inline std::string_view print_line(
    std::string_view text,
    std::size_t line_number
) {
    if (line_number == 0) {
        return {};
    }

    std::size_t line_start = 0;
    for (std::size_t current_line = 1;
         current_line < line_number;
         ++current_line) {
        const std::size_t newline = text.find('\n', line_start);
        if (newline == std::string_view::npos) {
            return {};
        }
        line_start = newline + 1;
    }

    const std::size_t line_end = text.find('\n', line_start);
    return text.substr(
        line_start,
        line_end == std::string_view::npos
            ? text.size() - line_start
            : line_end - line_start
    );
}
int run_shell();
int run_cli(int argc, char* argv[]);
}