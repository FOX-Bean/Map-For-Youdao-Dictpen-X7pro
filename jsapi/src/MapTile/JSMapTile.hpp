#pragma once

#include <jqutil_v2/jqutil.h>

using namespace JQUTIL_NS;

class JSMapTile : public JQPublishObject
{
public:
    JSMapTile();
    ~JSMapTile();

    void downloadTile(JQAsyncInfo &info);
    void tilePath(JQAsyncInfo &info);
    void tileDataUrl(JQAsyncInfo &info);
    void downloadTileAsDataUrl(JQAsyncInfo &info);
    void downloadBatch(JQAsyncInfo &info);
    void locateByIp(JQAsyncInfo &info);
    void searchPlace(JQAsyncInfo &info);
    void clearCache(JQAsyncInfo &info);
    void cacheCount(JQAsyncInfo &info);
};

JSValue createMapTile(JQModuleEnv *env);