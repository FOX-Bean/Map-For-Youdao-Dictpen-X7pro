#include "JSMapTile.hpp"
#include "MapTile.hpp"

#include <Exceptions/AssertFailed.hpp>

JSMapTile::JSMapTile() {}
JSMapTile::~JSMapTile() {}

void JSMapTile::downloadTile(JQAsyncInfo &info)
{
    try
    {
        ASSERT(info.Length() == 2);
        ASSERT(info[0].is_string());
        ASSERT(info[1].is_string());
        std::string url = info[0].string_value();
        std::string key = info[1].string_value();
        std::string path = MapTile::downloadTile(url, key);
        info.post(path);
    }
    catch (const std::exception &e) { info.postError(e.what()); }
}

void JSMapTile::tilePath(JQAsyncInfo &info)
{
    try
    {
        ASSERT(info.Length() == 1);
        ASSERT(info[0].is_string());
        std::string key = info[0].string_value();
        std::string path = MapTile::tilePath(key);
        info.post(path);
    }
    catch (const std::exception &e) { info.postError(e.what()); }
}

void JSMapTile::tileDataUrl(JQAsyncInfo &info)
{
    try
    {
        ASSERT(info.Length() == 1);
        ASSERT(info[0].is_string());
        std::string key = info[0].string_value();
        std::string url = MapTile::tileDataUrl(key);
        info.post(url);
    }
    catch (const std::exception &e) { info.postError(e.what()); }
}

void JSMapTile::downloadTileAsDataUrl(JQAsyncInfo &info)
{
    try
    {
        ASSERT(info.Length() == 2);
        ASSERT(info[0].is_string());
        ASSERT(info[1].is_string());
        std::string url = info[0].string_value();
        std::string key = info[1].string_value();
        std::string dataUrl = MapTile::downloadTileAsDataUrl(url, key);
        info.post(dataUrl);
    }
    catch (const std::exception &e) { info.postError(e.what()); }
}

void JSMapTile::downloadBatch(JQAsyncInfo &info)
{
    try
    {
        ASSERT(info.Length() == 1);
        ASSERT(info[0].is_string());
        std::string reqText = info[0].string_value();
        std::string result = MapTile::downloadBatch(reqText);
        info.post(result);
    }
    catch (const std::exception &e) { info.postError(e.what()); }
}

void JSMapTile::locateByIp(JQAsyncInfo &info)
{
    try
    {
        std::string json = MapTile::locateByIp();
        info.post(json);
    }
    catch (const std::exception &e) { info.postError(e.what()); }
}

void JSMapTile::searchPlace(JQAsyncInfo &info)
{
    try
    {
        ASSERT(info.Length() == 1);
        ASSERT(info[0].is_string());
        std::string query = info[0].string_value();
        std::string json = MapTile::searchPlace(query);
        info.post(json);
    }
    catch (const std::exception &e) { info.postError(e.what()); }
}

void JSMapTile::clearCache(JQAsyncInfo &info)
{
    try
    {
        int n = MapTile::clearCache();
        info.post(std::to_string(n));
    }
    catch (const std::exception &e) { info.postError(e.what()); }
}

void JSMapTile::cacheCount(JQAsyncInfo &info)
{
    try
    {
        int n = MapTile::cacheCount();
        info.post(std::to_string(n));
    }
    catch (const std::exception &e) { info.postError(e.what()); }
}

JSValue createMapTile(JQModuleEnv *env)
{
    JQFunctionTemplateRef tpl = JQFunctionTemplate::New(env, "MapTile");
    tpl->InstanceTemplate()->setObjectCreator([]()
                                              { return new JSMapTile(); });

    tpl->SetProtoMethodPromise("downloadTile", &JSMapTile::downloadTile);
    tpl->SetProtoMethodPromise("tilePath", &JSMapTile::tilePath);
    tpl->SetProtoMethodPromise("tileDataUrl", &JSMapTile::tileDataUrl);
    tpl->SetProtoMethodPromise("downloadTileAsDataUrl",
                               &JSMapTile::downloadTileAsDataUrl);
    tpl->SetProtoMethodPromise("downloadBatch", &JSMapTile::downloadBatch);
    tpl->SetProtoMethodPromise("locateByIp", &JSMapTile::locateByIp);
    tpl->SetProtoMethodPromise("searchPlace", &JSMapTile::searchPlace);
    tpl->SetProtoMethodPromise("clearCache", &JSMapTile::clearCache);
    tpl->SetProtoMethodPromise("cacheCount", &JSMapTile::cacheCount);

    JSMapTile::InitTpl(tpl);
    return tpl->CallConstructor();
}