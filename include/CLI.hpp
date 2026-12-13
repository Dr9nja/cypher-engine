#pragma once

#include <string_view>

namespace ceng {
inline constexpr std::string_view usage =
    "Cypher Engine CLI\n"
    "Usage: ceng read -file <path> [-key <hex>] \n"
    "       ceng run\n"
    "       ceng --version \n";

int run_cli(int argc, char* argv[]);

}