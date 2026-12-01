#include <vector>
#include <string>
#include <cstring>
#include <jquick_config.h>
#include <jqutil_v2/JQDefs.h>
#include <jqutil_v2/JQTemplateEnv.h>
#include <jqutil_v2/jqmisc.h>
#include <jsmodules/JSCModuleExtension.h>
#include "Shell/JSShell.hpp"
#include "MapTile/JSMapTile.hpp"

using namespace JQUTIL_NS;

static std::vector<std::string> exportList = {
    "Shell",
    "MapTile"
};

static int module_init(JSContext *ctx, JSModuleDef *m)
{
    auto env = JQModuleEnv::CreateModule(ctx, m, "editor");

    env->setModuleExport("Shell", createShell(env.get()));
    env->setModuleExport("MapTile", createMapTile(env.get()));

    env->setModuleExportDone(JS_UNDEFINED, exportList);
    return 0;
}

DEF_MODULE_LOAD_FUNC_EXPORT(editor, module_init, exportList)

extern "C" JQUICK_EXPORT void custom_init_jsapis()
{
    registerCModuleLoader("editor", &editor_module_load);
}