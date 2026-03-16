#pragma once

#include <string>
#include <vector>
#include <sstream>
#include <algorithm>
#include <cctype>

constexpr int SERVER_PORT = 9191;

inline std::vector<std::string> split_tokens(const std::string &line)
{
    std::vector<std::string> tokens;

    std::istringstream iss(line);

    std::string word;

    while (iss >> word)
    {
        tokens.push_back(word);
    }

    return tokens;
}

inline std::string to_upper_copy(const std::string &s)
{
    std::string out;

    out.reserve(s.size());

    for (char c : s)
    {
        out.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(c))));
    }

    return out;
}
