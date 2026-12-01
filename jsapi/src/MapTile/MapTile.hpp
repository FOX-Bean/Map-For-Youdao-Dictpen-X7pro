

#pragma once

#include <string>

class MapTile
{
public:
    static std::string appRoot();
    static std::string cacheDir();

    static std::string downloadTile(const std::string &url,
                                    const std::string &key);
    static std::string tilePath(const std::string &key);
    static std::string tileDataUrl(const std::string &key);
    static std::string downloadTileAsDataUrl(const std::string &url,
                                             const std::string &key);
    static std::string downloadBatch(const std::string &reqText);
    static std::string locateByIp();

    static int clearCache();
    static int cacheCount();

    static std::string searchPlace(const std::string &query);
};