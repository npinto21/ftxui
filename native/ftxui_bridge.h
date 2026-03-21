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

p21_ftxui_result p21_ftxui_app_create(void);
p21_ftxui_result p21_ftxui_screen_interactive(void);
p21_ftxui_result p21_ftxui_text(const char *value);
p21_ftxui_result p21_ftxui_vbox(void *items_handle);
p21_ftxui_result p21_ftxui_hbox(void *items_handle);
p21_ftxui_result p21_ftxui_border(void *node_handle);
p21_ftxui_result p21_ftxui_render(void *app_handle, void *node_handle);
p21_ftxui_result p21_ftxui_loop(void *app_handle);

#ifdef __cplusplus
}
#endif

#endif
