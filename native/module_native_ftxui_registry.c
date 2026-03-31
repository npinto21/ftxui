#include "modules/native/core_native_packages.h"
#include "module_native_ftxui_hooks.h"

#include <string.h>

static const NativeFuncSpec FTXUI_MODULE_FUNCS[] = {
    { "app_create", 0, { TYPE_ANY }, 1, TYPE_OBJ, 1, NATIVE_FUNC_NONE },
    { "screen_interactive", 0, { TYPE_ANY }, 1, TYPE_OBJ, 1, NATIVE_FUNC_NONE },
    { "text", 1, { TYPE_STRING }, 1, TYPE_OBJ, 1, NATIVE_FUNC_NONE },
    { "dynamic_text", 1, { TYPE_STRING }, 1, TYPE_OBJ, 1, NATIVE_FUNC_NONE },
    { "vbox", 1, { TYPE_ARRAY }, 1, TYPE_OBJ, 1, NATIVE_FUNC_NONE },
    { "hbox", 1, { TYPE_ARRAY }, 1, TYPE_OBJ, 1, NATIVE_FUNC_NONE },
    { "button", 1, { TYPE_STRING }, 1, TYPE_OBJ, 1, NATIVE_FUNC_NONE },
    { "input", 1, { TYPE_STRING }, 1, TYPE_OBJ, 1, NATIVE_FUNC_NONE },
    { "checkbox", 2, { TYPE_STRING, TYPE_BOOL }, 1, TYPE_OBJ, 1, NATIVE_FUNC_NONE },
    { "menu", 2, { TYPE_ARRAY, TYPE_INT }, 1, TYPE_OBJ, 1, NATIVE_FUNC_NONE },
    { "container_vertical", 1, { TYPE_ARRAY }, 1, TYPE_OBJ, 1, NATIVE_FUNC_NONE },
    { "container_horizontal", 1, { TYPE_ARRAY }, 1, TYPE_OBJ, 1, NATIVE_FUNC_NONE },
    { "color", 2, { TYPE_OBJ, TYPE_STRING }, 1, TYPE_OBJ, 1, NATIVE_FUNC_NONE },
    { "bg_color", 2, { TYPE_OBJ, TYPE_STRING }, 1, TYPE_OBJ, 1, NATIVE_FUNC_NONE },
    { "bold", 1, { TYPE_OBJ }, 1, TYPE_OBJ, 1, NATIVE_FUNC_NONE },
    { "on_click", 2, { TYPE_OBJ, TYPE_FUNC }, 0, TYPE_INT, 1, NATIVE_FUNC_NONE },
    { "on_change", 2, { TYPE_OBJ, TYPE_FUNC }, 0, TYPE_INT, 1, NATIVE_FUNC_NONE },
    { "on_enter", 2, { TYPE_OBJ, TYPE_FUNC }, 0, TYPE_INT, 1, NATIVE_FUNC_NONE },
    { "on_key", 3, { TYPE_OBJ, TYPE_STRING, TYPE_FUNC }, 0, TYPE_INT, 1, NATIVE_FUNC_NONE },
    { "widget_kind", 1, { TYPE_OBJ }, 1, TYPE_STRING, 1, NATIVE_FUNC_NONE },
    { "text_value", 1, { TYPE_OBJ }, 1, TYPE_STRING, 1, NATIVE_FUNC_NONE },
    { "set_text_value", 2, { TYPE_OBJ, TYPE_STRING }, 0, TYPE_INT, 1, NATIVE_FUNC_NONE },
    { "button_press_count", 1, { TYPE_OBJ }, 1, TYPE_INT, 1, NATIVE_FUNC_NONE },
    { "button_was_pressed", 1, { TYPE_OBJ }, 1, TYPE_BOOL, 1, NATIVE_FUNC_NONE },
    { "input_value", 1, { TYPE_OBJ }, 1, TYPE_STRING, 1, NATIVE_FUNC_NONE },
    { "input_changed", 1, { TYPE_OBJ }, 1, TYPE_BOOL, 1, NATIVE_FUNC_NONE },
    { "checkbox_checked", 1, { TYPE_OBJ }, 1, TYPE_BOOL, 1, NATIVE_FUNC_NONE },
    { "checkbox_changed", 1, { TYPE_OBJ }, 1, TYPE_BOOL, 1, NATIVE_FUNC_NONE },
    { "menu_selected", 1, { TYPE_OBJ }, 1, TYPE_INT, 1, NATIVE_FUNC_NONE },
    { "menu_selected_label", 1, { TYPE_OBJ }, 1, TYPE_STRING, 1, NATIVE_FUNC_NONE },
    { "menu_changed", 1, { TYPE_OBJ }, 1, TYPE_BOOL, 1, NATIVE_FUNC_NONE },
    { "border", 1, { TYPE_OBJ }, 1, TYPE_OBJ, 1, NATIVE_FUNC_NONE },
    { "render", 2, { TYPE_OBJ, TYPE_OBJ }, 0, TYPE_INT, 1, NATIVE_FUNC_NONE },
    { "stop", 1, { TYPE_OBJ }, 0, TYPE_INT, 1, NATIVE_FUNC_NONE },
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
