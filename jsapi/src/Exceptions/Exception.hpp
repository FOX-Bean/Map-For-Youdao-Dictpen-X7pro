

#pragma once

#include <stdexcept>
#include <string>

#define THROW_EXCEPTION(message) throw Exception(__FILE__, __LINE__, message)

class Exception : public std::runtime_error
{
public:
    Exception(const char *file, int line,
              const std::string &message)
        : std::runtime_error(message + " (in " + file + ":" + std::to_string(line) + ")") {}
};
