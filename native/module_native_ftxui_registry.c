#include "native/native.h"
#include "module_native_ftxui_hooks.h"

#include <string.h>

static const NativeFuncSpec FTXUI_MODULE_FUNCS[] = {
    { "app_create", 0, { TYPE_ANY }, 1, TYPE_OBJ, 1, NATIVE_FUNC_NONE },
    { "screen_interactive", 0, { TYPE_ANY }, 1, TYPE_OBJ, 1, NATIVE_FUNC_NONE },
    { "text", 1, { TYPE_STRING }, 1, TYPE_OBJ, 1, NATIVE_FUNC_NONE },
    { "vbox", 1, { TYPE_ARRAY }, 1, TYPE_OBJ, 1, NATIVE_FUNC_NONE },
    { "hbox", 1, { TYPE_ARRAY }, 1, TYPE_OBJ, 1, NATIVE_FUNC_NONE },
    { "border", 1, { TYPE_OBJ }, 1, TYPE_OBJ, 1, NATIVE_FUNC_NONE },
    { "render", 2, { TYPE_OBJ, TYPE_OBJ }, 0, TYPE_INT, 1, NATIVE_FUNC_NONE },
    { "loop", 1, { TYPE_OBJ }, 0, TYPE_INT, 1, NATIVE_FUNC_NONE },
};

static const NativePackageSpec FTXUI_MODULE_PACKAGE = {
    "ftxui_native",
    FTXUI_MODULE_FUNCS,
    (int)(sizeof(FTXUI_MODULE_FUNCS) / sizeof(FTXUI_MODULE_FUNCS[0]))
};

const NativePackageSpec *p21_module_ftxui_find_package(const char *path) {
    if (strcmp(path, "ftxui_native") == 0) {
        return &FTXUI_MODULE_PACKAGE;
    }
    return NULL;
}

const ModuleNativeRegistryProvider *p21_module_native_registry_provider(void) {
    static const ModuleNativeRegistryProvider provider = {
        "ftxui",
        p21_module_ftxui_find_package
    };
    return &provider;
}
