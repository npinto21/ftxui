#include "module_native_ftxui_hooks.h"
#include "ftxui_bridge.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

static void *parse_handle_from_object(Value object) {
    int i;
    if (object.type != VALUE_OBJECT) {
        return NULL;
    }
    for (i = 0; i < object.as.object.count; i++) {
        if (strcmp(object.as.object.keys[i], "_handle") == 0 &&
            object.as.object.values[i].type == VALUE_STRING) {
            void *handle = NULL;
            if (sscanf(object.as.object.values[i].as.string, "%p", &handle) == 1) {
                return handle;
            }
            return NULL;
        }
    }
    return NULL;
}

static p21_ftxui_handle_list make_handle_list_from_array(Value array_value, void ***allocated_items) {
    p21_ftxui_handle_list list;
    int i;
    list.items = NULL;
    list.count = 0;
    if (allocated_items) {
        *allocated_items = NULL;
    }
    if (array_value.type != VALUE_ARRAY || array_value.as.array.count == 0) {
        return list;
    }
    list.items = calloc((size_t)array_value.as.array.count, sizeof(void *));
    list.count = array_value.as.array.count;
    for (i = 0; i < array_value.as.array.count; i++) {
        list.items[i] = parse_handle_from_object(array_value.as.array.items[i]);
    }
    if (allocated_items) {
        *allocated_items = list.items;
    }
    return list;
}

int p21_module_ftxui_invoke(
    const char *package_path,
    const char *func_name,
    Value *args,
    int arg_count,
    ModuleNativeInvokeResult *result
) {
    p21_ftxui_result bridge_result;
    void **allocated_items = NULL;
    p21_ftxui_handle_list list;
    (void)arg_count;

    if (!result) {
        return 0;
    }

    result->handle = NULL;
    result->kind = NULL;
    result->error = NULL;

    if (strcmp(package_path, "ftxui_native") != 0) {
        return 0;
    }

    if (strcmp(func_name, "app_create") == 0) {
        bridge_result = p21_ftxui_app_create();
        result->kind = "ftxui.app";
    } else if (strcmp(func_name, "screen_interactive") == 0) {
        bridge_result = p21_ftxui_screen_interactive();
        result->kind = "ftxui.screen";
    } else if (strcmp(func_name, "text") == 0) {
        bridge_result = p21_ftxui_text(args[0].as.string);
        result->kind = "ftxui.text";
    } else if (strcmp(func_name, "vbox") == 0) {
        list = make_handle_list_from_array(args[0], &allocated_items);
        bridge_result = p21_ftxui_vbox(&list);
        result->kind = "ftxui.vbox";
    } else if (strcmp(func_name, "hbox") == 0) {
        list = make_handle_list_from_array(args[0], &allocated_items);
        bridge_result = p21_ftxui_hbox(&list);
        result->kind = "ftxui.hbox";
    } else if (strcmp(func_name, "border") == 0) {
        bridge_result = p21_ftxui_border(parse_handle_from_object(args[0]));
        result->kind = "ftxui.border";
    } else if (strcmp(func_name, "render") == 0) {
        bridge_result = p21_ftxui_render(parse_handle_from_object(args[0]), parse_handle_from_object(args[1]));
    } else if (strcmp(func_name, "loop") == 0) {
        bridge_result = p21_ftxui_loop(parse_handle_from_object(args[0]));
    } else {
        return 0;
    }

    free(allocated_items);
    result->handle = bridge_result.handle;
    result->error = bridge_result.error;
    return 1;
}

const ModuleNativeRuntimeProvider *p21_module_native_runtime_provider(void) {
    static const ModuleNativeRuntimeProvider provider = {
        "ftxui",
        p21_module_ftxui_invoke
    };
    return &provider;
}
