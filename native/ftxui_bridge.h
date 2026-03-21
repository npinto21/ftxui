#ifndef P21_FTXUI_BRIDGE_H
#define P21_FTXUI_BRIDGE_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    void *handle;
    const char *error;
} p21_ftxui_result;

typedef struct {
    void **items;
    int count;
} p21_ftxui_handle_list;

typedef void (*p21_ftxui_event_callback)(void *user_data, void *handle);

p21_ftxui_result p21_ftxui_app_create(void);
p21_ftxui_result p21_ftxui_screen_interactive(void);
p21_ftxui_result p21_ftxui_text(const char *value);
p21_ftxui_result p21_ftxui_dynamic_text(const char *value);
p21_ftxui_result p21_ftxui_vbox(void *items_handle);
p21_ftxui_result p21_ftxui_hbox(void *items_handle);
p21_ftxui_result p21_ftxui_button(const char *label);
p21_ftxui_result p21_ftxui_input(const char *value);
p21_ftxui_result p21_ftxui_checkbox(const char *label, int checked);
p21_ftxui_result p21_ftxui_menu(char **items, int count, int selected);
p21_ftxui_result p21_ftxui_container_vertical(void *items_handle);
p21_ftxui_result p21_ftxui_container_horizontal(void *items_handle);
p21_ftxui_result p21_ftxui_color(void *node_handle, const char *name);
p21_ftxui_result p21_ftxui_bg_color(void *node_handle, const char *name);
p21_ftxui_result p21_ftxui_bold(void *node_handle);
void p21_ftxui_set_on_click(void *handle, p21_ftxui_event_callback callback, void *user_data);
void p21_ftxui_set_on_change(void *handle, p21_ftxui_event_callback callback, void *user_data);
void p21_ftxui_set_on_enter(void *handle, p21_ftxui_event_callback callback, void *user_data);
void p21_ftxui_set_on_key(void *handle, const char *key_name, p21_ftxui_event_callback callback, void *user_data);
const char *p21_ftxui_widget_kind(void *handle);
const char *p21_ftxui_text_value(void *handle);
void p21_ftxui_set_text_value(void *handle, const char *value);
int p21_ftxui_button_press_count(void *handle);
int p21_ftxui_button_was_pressed(void *handle);
const char *p21_ftxui_input_value(void *handle);
int p21_ftxui_input_changed(void *handle);
int p21_ftxui_checkbox_checked(void *handle);
int p21_ftxui_checkbox_changed(void *handle);
int p21_ftxui_menu_selected(void *handle);
const char *p21_ftxui_menu_selected_label(void *handle);
int p21_ftxui_menu_changed(void *handle);
p21_ftxui_result p21_ftxui_border(void *node_handle);
p21_ftxui_result p21_ftxui_render(void *app_handle, void *node_handle);
p21_ftxui_result p21_ftxui_stop(void *app_handle);
p21_ftxui_result p21_ftxui_loop(void *app_handle);

#ifdef __cplusplus
}
#endif

#endif
