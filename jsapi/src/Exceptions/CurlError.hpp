

#pragma once

#include "Exception.hpp"
#include <curl/curl.h>

#define THROW_CURL_ERROR(errorCode) throw CurlError(__FILE__, __LINE__, errorCode)

class CurlError : public Exception
{
public:
    CurlError(const char *file, int line,
              CURLcode errorCode)
        : Exception(file, line,
                    "CURL error " + std::to_string(errorCode) + ": " +
                        std::string(curl_easy_strerror(errorCode))) {}
};
