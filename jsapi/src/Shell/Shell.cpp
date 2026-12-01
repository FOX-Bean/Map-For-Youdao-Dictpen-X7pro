#include "Shell.hpp"
#include <array>
#include <cstdio>
#include <cstring>

std::string Shell::exec(const std::string &cmd, size_t maxBytes)
{
    std::string fullCmd = cmd + " 2>&1";
    FILE *pipe = popen(fullCmd.c_str(), "r");
    if (!pipe)
        return "[error] popen failed\n";

    std::array<char, 4096> buffer;
    std::string result;
    if (maxBytes > 0)
        result.reserve(maxBytes < 65536 ? maxBytes : 65536);

    bool truncated = false;
    while (fgets(buffer.data(), static_cast<int>(buffer.size()), pipe) != nullptr)
    {
        size_t len = std::strlen(buffer.data());
        if (maxBytes > 0 && result.size() + len > maxBytes)
        {
            size_t remain = maxBytes - result.size();
            result.append(buffer.data(), remain);
            truncated = true;
            break;
        }
        result.append(buffer.data(), len);
    }

    if (truncated)
    {
        while (fgets(buffer.data(), static_cast<int>(buffer.size()), pipe) != nullptr)
        {
        }
    }

    pclose(pipe);

    if (truncated)
        result += "\n[output truncated]\n";
    return result;
}