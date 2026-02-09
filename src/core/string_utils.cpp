module httpserver.core;

import <algorithm>;
import <cctype>;
import <ranges>;

namespace httpserver::core {
    std::string trim(std::string_view str) {
        auto start = std::find_if_not(str.begin(), str.end(), [](unsigned char c) { return std::isspace(c); });
        auto end = std::find_if_not(str.rbegin(), str.rend(), [](unsigned char c) { return std::isspace(c); }).base();
        return (start != str.end()) ? std::string(start, end) : std::string();
    }

    std::string to_lower(std::string_view str) {
        std::string result(str);
        std::ranges::transform(result, result.begin(), [](unsigned char c) { return std::tolower(c); });
        return result;
    }
}