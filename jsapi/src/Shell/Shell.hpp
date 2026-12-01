#pragma once

#include <string>
#include <cstddef>

class Shell
{
public:
    static std::string exec(const std::string &cmd, size_t maxBytes = 0);
};