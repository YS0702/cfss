#pragma once

#include <string>

enum class ForwardType
{
    NONE = 0,
    UNCONDITIONAL = 1,
    NO_REPLY = 2,
    BUSY = 3
};

inline std::string forward_type_to_string(ForwardType t)
{
    switch (t)
    {
        case ForwardType::UNCONDITIONAL: return "UNCONDITIONAL";
        case ForwardType::NO_REPLY:       return "NO_REPLY";
        case ForwardType::BUSY:           return "BUSY";
        default:                          return "NONE";
    }
}
