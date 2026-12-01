#pragma once

#include <jqutil_v2/jqutil.h>

using namespace JQUTIL_NS;

class JSShell : public JQPublishObject
{
public:
    JSShell();
    ~JSShell();

    void exec(JQAsyncInfo &info);
};

JSValue createShell(JQModuleEnv *env);