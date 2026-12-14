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
    "\n"
    "\n"
    "                                   %########\n"
    "                                 #############\n"
    "                               ################\n"
    "                            %####################\n"
    "                          ########################\n"
    "                       %############################\n"
    "                     #############% #################%\n"
    "                   #############    ######## ##########\n"
    "                 ############%      ########  %##########\n"
    "                  #########         ########    ##########\n"
    "                   #####%           ########     %##########\n"
    "                    %#%          %##########       ##########\n"
    "                               ############%        %##########\n"
    "                             ###############          ##########\n"
    "                          %#################           %##########\n"
    "                        %###################           %#########%\n"
    "                      ############% ########          #########%%\n"
    "                    ############%   ########        %#########%\n"
    "                    %#########      ########       ##########\n"
    "                      #####%        ########     %#########%\n"
    "                       %#%          ########    ##########\n"
    "                                    ########  %#########%\n"
    "                                    ######## ##########\n"
    "                                    #################%\n"
    "                                    ################\n"
    "                                    ##############\n"
    "                                    #############\n"
    "                                    ###########%\n"
    "                                    #########%\n"
    "                                    ########\n"
    "\n";

namespace ceng {
inline constexpr std::string_view usage =
    "Cypher Engine CLI\n"
    "ceng v0.1.3 (" CENG_PLATFORM ")\n"
    "Usage examples: \n"
    "ceng read -file <path> [-key <hex>] \n"
    "ceng studio\n"
    "ceng --version\n";

// read second line so no need to declare version somewhere else
inline std::string_view second_line(std::string_view text) {
    const std::size_t first_newline = text.find('\n');
    if (first_newline == std::string_view::npos) {
        return text;
    }

    text.remove_prefix(first_newline + 1);

    const std::size_t second_line = text.find('\n');
    return text.substr (
        0, second_line == std::string_view::npos
            ? text.size()
            : second_line
    );
}

int run_cli(int argc, char* argv[]);

}