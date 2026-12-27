//Some colors for better console look ;3

#pragma once

#include <string>
#include <string_view>

namespace ansi {
    constexpr std::string_view reset = "\033[0m";
    constexpr std::string_view bold = "\033[1m";
    constexpr std::string_view dim = "\033[2m";

    constexpr std::string_view red = "\033[31m";
    constexpr std::string_view green = "\033[32m";
    constexpr std::string_view yellow = "\033[33m";
    constexpr std::string_view blue = "\033[34m";
    constexpr std::string_view cyan = "\033[36m";
    constexpr std::string_view gray = "\033[90m";

    inline std::string wrap(
        std::string_view color,
        std::string_view text
    ) {
        std::string result;
        result.reserve(color.size() + text.size() + reset.size());
        result.append(color);
        result.append(text);
        result.append(reset);
        return result;
    }

    inline std::string red_text(std::string_view text) {
        return wrap(red, text);
    }

    inline std::string green_text(std::string_view text) {
        return wrap(green, text);
    }
}