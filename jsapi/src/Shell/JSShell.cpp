#include "JSShell.hpp"
#include "Shell.hpp"
#include <Exceptions/AssertFailed.hpp>

JSShell::JSShell() {}
JSShell::~JSShell() {}

void JSShell::exec(JQAsyncInfo &info)
{
    try
    {
        ASSERT(info.Length() == 1);
        ASSERT(info[0].is_string());
        std::string cmd = info[0].string_value();
        std::string output = Shell::exec(cmd);
        info.post(output);
    }
    catch (const std::exception &e)
    {
        info.postError(e.what());
    }
}

JSValue createShell(JQModuleEnv *env)
{
    JQFunctionTemplateRef tpl = JQFunctionTemplate::New(env, "Shell");
    tpl->InstanceTemplate()->setObjectCreator([]()
                                              { return new JSShell(); });

    tpl->SetProtoMethodPromise("exec", &JSShell::exec);

    JSShell::InitTpl(tpl);
    return tpl->CallConstructor();
}