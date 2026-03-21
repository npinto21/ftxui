#include "module_native_ftxui_hooks.h"
#include "ftxui_bridge.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    ModuleNativeHostApi host;
    Value handler;
    char *event_type;
    char *event_key;
} FTXUICallbackBinding;

static char *copy_text(const char *text) {
    size_t len = strlen(text);
    char *result = malloc(len + 1);
    memcpy(result, text, len + 1);
    return result;
}

static Value make_object_local(char **keys, Value *values, int count) {
    Value value;
    value.type = VALUE_OBJECT;
    value.as.object.keys = keys;
    value.as.object.values = values;
    value.as.object.count = count;
    return value;
}

static Value make_void_local(void) {
    Value value;
    value.type = VALUE_VOID;
    return value;
}

static Value make_bool_local(int boolean) {
    Value value;
    value.type = VALUE_BOOL;
    value.as.boolean = boolean;
    return value;
}

static Value make_int_local(long long integer) {
    Value value;
    value.type = VALUE_INT;
    value.as.integer = integer;
    return value;
}

static Value make_string_copy_local(const char *string) {
    Value value;
    value.type = VALUE_STRING;
    value.as.string = copy_text(string);
    return value;
}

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

static int parse_string_array(Value array_value, char ***out_items, int *out_count) {
    int i;
    char **items;
    if (out_items) {
        *out_items = NULL;
    }
    if (out_count) {
        *out_count = 0;
    }
    if (array_value.type != VALUE_ARRAY) {
        return 0;
    }
    if (array_value.as.array.count == 0) {
        return 1;
    }
    items = calloc((size_t)array_value.as.array.count, sizeof(char *));
    for (i = 0; i < array_value.as.array.count; i++) {
        if (array_value.as.array.items[i].type != VALUE_STRING) {
            int j;
            for (j = 0; j < i; j++) {
                free(items[j]);
            }
            free(items);
            return 0;
        }
        items[i] = strdup(array_value.as.array.items[i].as.string);
    }
    if (out_items) {
        *out_items = items;
    } else {
        for (i = 0; i < array_value.as.array.count; i++) {
            free(items[i]);
        }
        free(items);
    }
    if (out_count) {
        *out_count = array_value.as.array.count;
    }
    return 1;
}

static Value make_event_value_from_handle(const char *event_type, const char *event_key, void *handle) {
    char **keys;
    Value *values;
    int count = 2;
    const char *kind = p21_ftxui_widget_kind(handle);

    if (strcmp(event_type, "key") == 0) {
        count = 3;
    } else if (strcmp(event_type, "click") == 0 || strcmp(event_type, "enter") == 0) {
        count = 3;
    } else if (strcmp(kind, "ftxui.input") == 0) {
        count = 3;
    } else if (strcmp(kind, "ftxui.checkbox") == 0) {
        count = 3;
    } else if (strcmp(kind, "ftxui.menu") == 0) {
        count = 4;
    }

    keys = calloc((size_t)count, sizeof(char *));
    values = calloc((size_t)count, sizeof(Value));
    keys[0] = copy_text("type");
    values[0] = make_string_copy_local(event_type);
    keys[1] = copy_text("kind");
    values[1] = make_string_copy_local(kind ? kind : "");

    if (strcmp(event_type, "key") == 0) {
        keys[2] = copy_text("key");
        values[2] = make_string_copy_local(event_key ? event_key : "");
    } else if (strcmp(event_type, "click") == 0 || strcmp(event_type, "enter") == 0) {
        keys[2] = copy_text("count");
        values[2] = make_int_local(p21_ftxui_button_press_count(handle));
    } else if (strcmp(kind, "ftxui.input") == 0) {
        keys[2] = copy_text("value");
        values[2] = make_string_copy_local(p21_ftxui_input_value(handle));
    } else if (strcmp(kind, "ftxui.checkbox") == 0) {
        keys[2] = copy_text("checked");
        values[2] = make_bool_local(p21_ftxui_checkbox_checked(handle));
    } else if (strcmp(kind, "ftxui.menu") == 0) {
        keys[2] = copy_text("selected");
        values[2] = make_int_local(p21_ftxui_menu_selected(handle));
        keys[3] = copy_text("label");
        values[3] = make_string_copy_local(p21_ftxui_menu_selected_label(handle));
    }

    return make_object_local(keys, values, count);
}

static void ftxui_callback_invoke(void *user_data, void *handle) {
    FTXUICallbackBinding *binding = (FTXUICallbackBinding *)user_data;
    Value event_arg;
    Value result_value;
    Value error_value;

    if (!binding || !binding->host.call_function) {
        return;
    }

    event_arg = make_event_value_from_handle(binding->event_type, binding->event_key, handle);
    result_value = make_void_local();
    error_value = make_void_local();

    if (binding->host.call_function(binding->host.userdata, binding->handler, &event_arg, 1, &result_value, &error_value)) {
        binding->host.free_value(result_value);
    } else {
        binding->host.free_value(error_value);
    }
    binding->host.free_value(event_arg);
}

int p21_module_ftxui_invoke(
    const char *package_path,
    const char *func_name,
    Value *args,
    int arg_count,
    const ModuleNativeHostApi *host,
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
    result->has_value = 0;
    result->value = make_void_local();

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
    } else if (strcmp(func_name, "dynamic_text") == 0) {
        bridge_result = p21_ftxui_dynamic_text(args[0].as.string);
        result->kind = "ftxui.dynamic_text";
    } else if (strcmp(func_name, "vbox") == 0) {
        list = make_handle_list_from_array(args[0], &allocated_items);
        bridge_result = p21_ftxui_vbox(&list);
        result->kind = "ftxui.vbox";
    } else if (strcmp(func_name, "hbox") == 0) {
        list = make_handle_list_from_array(args[0], &allocated_items);
        bridge_result = p21_ftxui_hbox(&list);
        result->kind = "ftxui.hbox";
    } else if (strcmp(func_name, "button") == 0) {
        bridge_result = p21_ftxui_button(args[0].as.string);
        result->kind = "ftxui.button";
    } else if (strcmp(func_name, "input") == 0) {
        bridge_result = p21_ftxui_input(args[0].as.string);
        result->kind = "ftxui.input";
    } else if (strcmp(func_name, "checkbox") == 0) {
        bridge_result = p21_ftxui_checkbox(args[0].as.string, args[1].as.boolean ? 1 : 0);
        result->kind = "ftxui.checkbox";
    } else if (strcmp(func_name, "menu") == 0) {
        char **items = NULL;
        int item_count = 0;
        int i;
        if (!parse_string_array(args[0], &items, &item_count)) {
            result->error = "menu requires an array of strings";
            return 1;
        }
        bridge_result = p21_ftxui_menu(items, item_count, (int)args[1].as.integer);
        for (i = 0; i < item_count; i++) {
            free(items[i]);
        }
        free(items);
        result->kind = "ftxui.menu";
    } else if (strcmp(func_name, "container_vertical") == 0) {
        list = make_handle_list_from_array(args[0], &allocated_items);
        bridge_result = p21_ftxui_container_vertical(&list);
        result->kind = "ftxui.container_vertical";
    } else if (strcmp(func_name, "container_horizontal") == 0) {
        list = make_handle_list_from_array(args[0], &allocated_items);
        bridge_result = p21_ftxui_container_horizontal(&list);
        result->kind = "ftxui.container_horizontal";
    } else if (strcmp(func_name, "color") == 0) {
        bridge_result = p21_ftxui_color(parse_handle_from_object(args[0]), args[1].as.string);
        result->kind = "ftxui.color";
    } else if (strcmp(func_name, "bg_color") == 0) {
        bridge_result = p21_ftxui_bg_color(parse_handle_from_object(args[0]), args[1].as.string);
        result->kind = "ftxui.bg_color";
    } else if (strcmp(func_name, "bold") == 0) {
        bridge_result = p21_ftxui_bold(parse_handle_from_object(args[0]));
        result->kind = "ftxui.bold";
    } else if (strcmp(func_name, "on_click") == 0) {
        FTXUICallbackBinding *binding;
        if (!host) {
            result->error = "host API not available for on_click";
            return 1;
        }
        binding = calloc(1, sizeof(FTXUICallbackBinding));
        binding->host = *host;
        binding->handler = host->copy_value(args[1]);
        binding->event_type = copy_text("click");
        p21_ftxui_set_on_click(parse_handle_from_object(args[0]), ftxui_callback_invoke, binding);
        return 1;
    } else if (strcmp(func_name, "on_change") == 0) {
        FTXUICallbackBinding *binding;
        if (!host) {
            result->error = "host API not available for on_change";
            return 1;
        }
        binding = calloc(1, sizeof(FTXUICallbackBinding));
        binding->host = *host;
        binding->handler = host->copy_value(args[1]);
        binding->event_type = copy_text("change");
        p21_ftxui_set_on_change(parse_handle_from_object(args[0]), ftxui_callback_invoke, binding);
        return 1;
    } else if (strcmp(func_name, "on_enter") == 0) {
        FTXUICallbackBinding *binding;
        if (!host) {
            result->error = "host API not available for on_enter";
            return 1;
        }
        binding = calloc(1, sizeof(FTXUICallbackBinding));
        binding->host = *host;
        binding->handler = host->copy_value(args[1]);
        binding->event_type = copy_text("enter");
        p21_ftxui_set_on_enter(parse_handle_from_object(args[0]), ftxui_callback_invoke, binding);
        return 1;
    } else if (strcmp(func_name, "on_key") == 0) {
        FTXUICallbackBinding *binding;
        if (!host) {
            result->error = "host API not available for on_key";
            return 1;
        }
        binding = calloc(1, sizeof(FTXUICallbackBinding));
        binding->host = *host;
        binding->handler = host->copy_value(args[2]);
        binding->event_type = copy_text("key");
        binding->event_key = copy_text(args[1].as.string);
        p21_ftxui_set_on_key(parse_handle_from_object(args[0]), args[1].as.string, ftxui_callback_invoke, binding);
        return 1;
    } else if (strcmp(func_name, "widget_kind") == 0) {
        const char *kind = p21_ftxui_widget_kind(parse_handle_from_object(args[0]));
        result->has_value = 1;
        result->value = make_string_copy_local(kind ? kind : "");
        return 1;
    } else if (strcmp(func_name, "text_value") == 0) {
        const char *text = p21_ftxui_text_value(parse_handle_from_object(args[0]));
        result->has_value = 1;
        result->value = make_string_copy_local(text ? text : "");
        return 1;
    } else if (strcmp(func_name, "set_text_value") == 0) {
        p21_ftxui_set_text_value(parse_handle_from_object(args[0]), args[1].as.string);
        return 1;
    } else if (strcmp(func_name, "button_press_count") == 0) {
        result->has_value = 1;
        result->value = make_int_local(p21_ftxui_button_press_count(parse_handle_from_object(args[0])));
        return 1;
    } else if (strcmp(func_name, "button_was_pressed") == 0) {
        result->has_value = 1;
        result->value = make_bool_local(p21_ftxui_button_was_pressed(parse_handle_from_object(args[0])));
        return 1;
    } else if (strcmp(func_name, "input_value") == 0) {
        const char *text = p21_ftxui_input_value(parse_handle_from_object(args[0]));
        result->has_value = 1;
        result->value = make_string_copy_local(text ? text : "");
        return 1;
    } else if (strcmp(func_name, "input_changed") == 0) {
        result->has_value = 1;
        result->value = make_bool_local(p21_ftxui_input_changed(parse_handle_from_object(args[0])));
        return 1;
    } else if (strcmp(func_name, "checkbox_checked") == 0) {
        result->has_value = 1;
        result->value = make_bool_local(p21_ftxui_checkbox_checked(parse_handle_from_object(args[0])));
        return 1;
    } else if (strcmp(func_name, "checkbox_changed") == 0) {
        result->has_value = 1;
        result->value = make_bool_local(p21_ftxui_checkbox_changed(parse_handle_from_object(args[0])));
        return 1;
    } else if (strcmp(func_name, "menu_selected") == 0) {
        result->has_value = 1;
        result->value = make_int_local(p21_ftxui_menu_selected(parse_handle_from_object(args[0])));
        return 1;
    } else if (strcmp(func_name, "menu_selected_label") == 0) {
        const char *label = p21_ftxui_menu_selected_label(parse_handle_from_object(args[0]));
        result->has_value = 1;
        result->value = make_string_copy_local(label ? label : "");
        return 1;
    } else if (strcmp(func_name, "menu_changed") == 0) {
        result->has_value = 1;
        result->value = make_bool_local(p21_ftxui_menu_changed(parse_handle_from_object(args[0])));
        return 1;
    } else if (strcmp(func_name, "border") == 0) {
        bridge_result = p21_ftxui_border(parse_handle_from_object(args[0]));
        result->kind = "ftxui.border";
    } else if (strcmp(func_name, "render") == 0) {
        bridge_result = p21_ftxui_render(parse_handle_from_object(args[0]), parse_handle_from_object(args[1]));
    } else if (strcmp(func_name, "stop") == 0) {
        bridge_result = p21_ftxui_stop(parse_handle_from_object(args[0]));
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
