#pragma once

#include <string_view>

namespace ceng {
inline constexpr std::string_view usage =
    "Cypher Engine CLI\n"
    "       ceng v0.1.1\n"
    "       ceng read -file <path> [-key <hex>] \n"
    "       ceng studio\n"
    "       ceng --version\n";

int run_cli(int argc, char* argv[]);

}