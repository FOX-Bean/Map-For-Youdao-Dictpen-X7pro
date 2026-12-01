
#include "MapTile.hpp"
#include <curl/curl.h>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <dirent.h>
#include <string>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <utility>
#include <vector>
#include <map>
#include <list>

namespace {

// ================= 极限内存配置 =================
static const char *APP_NAME = "MapApp";
static const size_t MAX_CACHE_FILES = 200;
static const size_t MEM_CACHE_MAX   = 20;
static const long HTTP_TIMEOUT_S    = 8L;
static const long CONNECT_TIMEOUT_S = 5L;
// ===============================================

const char kB64Table[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

std::string base64Encode(const unsigned char *data, size_t len) {
    std::string out;
    out.reserve(((len + 2) / 3) * 4);
    size_t i = 0;
    while (i + 3 <= len) {
        unsigned int n = (static_cast<unsigned int>(data[i]) << 16)
                       | (static_cast<unsigned int>(data[i + 1]) << 8)
                       |  static_cast<unsigned int>(data[i + 2]);
        out.push_back(kB64Table[(n >> 18) & 0x3F]);
        out.push_back(kB64Table[(n >> 12) & 0x3F]);
        out.push_back(kB64Table[(n >> 6) & 0x3F]);
        out.push_back(kB64Table[n & 0x3F]);
        i += 3;
    }
    size_t rem = len - i;
    if (rem == 1) {
        unsigned int n = static_cast<unsigned int>(data[i]) << 16;
        out.push_back(kB64Table[(n >> 18) & 0x3F]);
        out.push_back(kB64Table[(n >> 12) & 0x3F]);
        out.push_back('=');
        out.push_back('=');
    } else if (rem == 2) {
        unsigned int n = (static_cast<unsigned int>(data[i]) << 16)
                       | (static_cast<unsigned int>(data[i + 1]) << 8);
        out.push_back(kB64Table[(n >> 18) & 0x3F]);
        out.push_back(kB64Table[(n >> 12) & 0x3F]);
        out.push_back(kB64Table[(n >> 6) & 0x3F]);
        out.push_back('=');
    }
    return out;
}

std::string readFileAll(const std::string &path) {
    FILE *fp = fopen(path.c_str(), "rb");
    if (!fp) return std::string();
    fseek(fp, 0, SEEK_END);
    long sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (sz <= 0) { fclose(fp); return std::string(); }
    std::string out;
    out.resize(static_cast<size_t>(sz));
    size_t got = fread(&out[0], 1, static_cast<size_t>(sz), fp);
    fclose(fp);
    if (got != static_cast<size_t>(sz)) return std::string();
    return out;
}

void ensureCurlInit() {
    static bool done = false;
    if (!done) { curl_global_init(CURL_GLOBAL_DEFAULT); done = true; }
}

void mkdirP(const std::string &path) {
    if (path.empty()) return;
    std::string cur;
    for (size_t i = 0; i < path.size(); i++) {
        cur.push_back(path[i]);
        if (path[i] == '/' || i == path.size() - 1) {
            std::string dir = cur;
            while (dir.size() > 1 && dir.back() == '/') dir.pop_back();
            if (dir.empty() || dir == "/") continue;
            struct stat st;
            if (stat(dir.c_str(), &st) != 0) ::mkdir(dir.c_str(), 0755);
        }
    }
}

std::string sanitizeKey(const std::string &key) {
    std::string out;
    for (size_t i = 0; i < key.size(); i++) {
        char c = key[i];
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '_' || c == '-')
            out.push_back(c);
        else out.push_back('_');
    }
    return out;
}

size_t writeToFile(void *ptr, size_t size, size_t nmemb, void *userdata) {
    FILE *fp = static_cast<FILE *>(userdata);
    return fwrite(ptr, size, nmemb, fp);
}

size_t writeToString(void *ptr, size_t size, size_t nmemb, void *userdata) {
    std::string *s = static_cast<std::string *>(userdata);
    s->append(static_cast<const char *>(ptr), size * nmemb);
    return size * nmemb;
}

void trimCache(const std::string &dir) {
    DIR *d = opendir(dir.c_str());
    if (!d) return;
    std::vector<std::pair<time_t, std::string> > files;
    struct dirent *ent;
    while ((ent = readdir(d)) != nullptr) {
        if (ent->d_name[0] == '.') continue;
        std::string p = dir + "/" + ent->d_name;
        struct stat st;
        if (stat(p.c_str(), &st) == 0 && S_ISREG(st.st_mode))
            files.push_back(std::make_pair(st.st_mtime, p));
    }
    closedir(d);
    if (files.size() <= MAX_CACHE_FILES) return;
    std::sort(files.begin(), files.end());
    size_t removeCount = files.size() - MAX_CACHE_FILES;
    for (size_t i = 0; i < removeCount; i++) ::unlink(files[i].second.c_str());
}

std::string detectMimeAndDataUrl(const std::string &raw) {
    if (raw.size() >= 8 && (unsigned char)raw[0] == 0x89 && (unsigned char)raw[1] == 0x50) {
        std::string b64 = base64Encode(reinterpret_cast<const unsigned char *>(raw.data()), raw.size());
        return "data:image/png;base64," + b64;
    }
    if (raw.size() >= 3 && (unsigned char)raw[0] == 0xFF && (unsigned char)raw[1] == 0xD8) {
        std::string b64 = base64Encode(reinterpret_cast<const unsigned char *>(raw.data()), raw.size());
        return "data:image/jpeg;base64," + b64;
    }
    if (raw.size() >= 12 && raw[0] == 'R' && raw[1] == 'I' && raw[2] == 'F' && raw[3] == 'F' && 
        raw[8] == 'W' && raw[9] == 'E' && raw[10] == 'B' && raw[11] == 'P') {
        std::string b64 = base64Encode(reinterpret_cast<const unsigned char *>(raw.data()), raw.size());
        return "data:image/webp;base64," + b64;
    }
    return std::string();
}

void setBrowserHeaders(CURL *curl) {
    curl_easy_setopt(curl, CURLOPT_USERAGENT,
        "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/120.0.0.0 Safari/537.36");
    curl_easy_setopt(curl, CURLOPT_REFERER, "https://www.amap.com/");
    struct curl_slist *headers = NULL;
    headers = curl_slist_append(headers, "Accept: image/png, image/jpeg, image/*;q=0.8");
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
}

std::map<std::string, std::string> g_memMap;
std::list<std::string> g_memOrder;

std::string memGet(const std::string &key) {
    std::map<std::string, std::string>::iterator it = g_memMap.find(key);
    if (it == g_memMap.end()) return std::string();
    for (std::list<std::string>::iterator lit = g_memOrder.begin(); lit != g_memOrder.end(); ++lit) {
        if (*lit == key) { g_memOrder.erase(lit); break; }
    }
    g_memOrder.push_back(key);
    return it->second;
}

void memPut(const std::string &key, const std::string &val) {
    if (val.empty()) return;
    if (g_memMap.find(key) == g_memMap.end()) {
        g_memOrder.push_back(key);
    } else {
        for (std::list<std::string>::iterator lit = g_memOrder.begin(); lit != g_memOrder.end(); ++lit) {
            if (*lit == key) { g_memOrder.erase(lit); break; }
        }
        g_memOrder.push_back(key);
    }
    g_memMap[key] = val;
    while (g_memOrder.size() > MEM_CACHE_MAX) {
        const std::string &old = g_memOrder.front();
        g_memMap.erase(old);
        g_memOrder.pop_front();
    }
}
} // namespace

std::string MapTile::appRoot() { return std::string("/userdisk/Favorite/") + APP_NAME; }
std::string MapTile::cacheDir() { return appRoot() + "/tiles"; }

std::string MapTile::tilePath(const std::string &key) {
    std::string dir = cacheDir();
    mkdirP(dir);
    std::string path = dir + "/" + sanitizeKey(key) + ".img";
    struct stat st;
    if (stat(path.c_str(), &st) == 0 && st.st_size > 0) return path;
    return "";
}

std::string MapTile::downloadTile(const std::string &url, const std::string &key) {
    std::string cached = tilePath(key);
    if (!cached.empty()) return cached;
    std::string dir = cacheDir();
    mkdirP(dir);
    ensureCurlInit();
    std::string safe = sanitizeKey(key);
    std::string tmpPath = dir + "/." + safe + ".tmp";
    std::string finalPath = dir + "/" + safe + ".img";

    FILE *fp = fopen(tmpPath.c_str(), "wb");
    if (!fp) return "";

    CURL *curl = curl_easy_init();
    if (!curl) { fclose(fp); ::unlink(tmpPath.c_str()); return ""; }

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeToFile);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, fp);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, HTTP_TIMEOUT_S);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, CONNECT_TIMEOUT_S);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
    setBrowserHeaders(curl);

    CURLcode rc = curl_easy_perform(curl);
    long httpCode = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &httpCode);
    curl_easy_cleanup(curl);
    fclose(fp);

    if (rc != CURLE_OK || httpCode < 200 || httpCode >= 300) {
        ::unlink(tmpPath.c_str());
        return "";
    }
    std::string raw = readFileAll(tmpPath);
    if (raw.empty() || detectMimeAndDataUrl(raw).empty()) {
        ::unlink(tmpPath.c_str());
        return "";
    }
    if (::rename(tmpPath.c_str(), finalPath.c_str()) != 0) {
        ::unlink(tmpPath.c_str());
        return "";
    }
    trimCache(dir);
    return finalPath;
}

std::string MapTile::tileDataUrl(const std::string &key) {
    std::string mem = memGet(key);
    if (!mem.empty()) return mem;

    std::string path = tilePath(key);
    if (path.empty()) return "";
    std::string raw = readFileAll(path);
    if (raw.empty()) return "";
    std::string du = detectMimeAndDataUrl(raw);
    if (!du.empty()) memPut(key, du);
    return du;
}

std::string MapTile::downloadTileAsDataUrl(const std::string &url, const std::string &key) {
    std::string mem = memGet(key);
    if (!mem.empty()) return mem;

    std::string du = tileDataUrl(key);
    if (!du.empty()) return du;

    std::string path = downloadTile(url, key);
    if (path.empty()) return "";
    std::string raw = readFileAll(path);
    return detectMimeAndDataUrl(raw);
}

// 【关键修改】此处修复了网络请求，增加了 UA 与 错误码返回
std::string MapTile::locateByIp() {
    ensureCurlInit();
    CURL *curl = curl_easy_init();
    if (!curl) return "CURL_ERR_INIT";
    std::string response;
    
    // 使用 HTTPS 协议且不带任何屏蔽词
    curl_easy_setopt(curl, CURLOPT_URL, "https://ipinfo.io/json");
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeToString);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 5L);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 3L);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    
    // 必须设置 User-Agent，否则极易被服务器拦截
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/120.0.0.0 Safari/537.36");
    
    // 忽略证书验证，防止设备缺少 CA 证书库
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
    
    CURLcode rc = curl_easy_perform(curl);
    curl_easy_cleanup(curl);
    
    // 如果 curl 失败，直接返回错误码，让前端看到！
    if (rc != CURLE_OK) {
        return "CURL_ERR_" + std::to_string(rc);
    }
    
    if (response.empty()) {
        return "CURL_ERR_EMPTY";
    }
    return response;
}

int MapTile::clearCache() {
    g_memMap.clear();
    g_memOrder.clear();
    std::string dir = cacheDir();
    DIR *d = opendir(dir.c_str());
    if (!d) return 0;
    int count = 0;
    struct dirent *ent;
    while ((ent = readdir(d)) != nullptr) {
        if (ent->d_name[0] == '.') continue;
        std::string p = dir + "/" + ent->d_name;
        struct stat st;
        if (stat(p.c_str(), &st) == 0 && S_ISREG(st.st_mode)) {
            if (::unlink(p.c_str()) == 0) count++;
        }
    }
    closedir(d);
    return count;
}