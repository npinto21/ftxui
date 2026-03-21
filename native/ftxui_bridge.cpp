#include "ftxui_bridge.h"

#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>
#include <ftxui/screen/screen.hpp>

#include <memory>
#include <string>
#include <utility>
#include <vector>
#include <unistd.h>

using ftxui::Component;
using ftxui::Color;
using ftxui::Element;
using ftxui::Elements;
using ftxui::Event;
using ftxui::Renderer;
using ftxui::ScreenInteractive;

enum class P21FTXUIHandleKind {
    Target,
    Element,
    Component,
};

struct p21_ftxui_handle {
    P21FTXUIHandleKind kind = P21FTXUIHandleKind::Element;
    const char *widget_kind = nullptr;
    Element element;
    Component component;
    ScreenInteractive *screen = nullptr;
    std::shared_ptr<std::string> string_state;
    std::shared_ptr<bool> bool_state;
    std::shared_ptr<int> int_state;
    std::shared_ptr<std::vector<std::string>> string_list_state;
    std::string initial_string_value;
    int initial_int_value = 0;
    int initial_bool_value = 0;
    p21_ftxui_event_callback on_click = nullptr;
    void *on_click_user_data = nullptr;
    p21_ftxui_event_callback on_change = nullptr;
    void *on_change_user_data = nullptr;
    p21_ftxui_event_callback on_enter = nullptr;
    void *on_enter_user_data = nullptr;
    struct KeyBinding {
        std::string key;
        p21_ftxui_event_callback callback = nullptr;
        void *user_data = nullptr;
    };
    std::vector<KeyBinding> key_bindings;
    std::string rendered;
};

static std::string g_last_rendered_frame;

static p21_ftxui_result ok_element(Element element) {
    p21_ftxui_result result;
    p21_ftxui_handle *handle = new p21_ftxui_handle();
    handle->kind = P21FTXUIHandleKind::Element;
    handle->widget_kind = "ftxui.element";
    handle->element = std::move(element);
    result.handle = handle;
    result.error = nullptr;
    return result;
}

static p21_ftxui_result ok_component(
    Component component,
    std::shared_ptr<std::string> string_state = nullptr,
    std::shared_ptr<bool> bool_state = nullptr,
    std::shared_ptr<int> int_state = nullptr,
    std::shared_ptr<std::vector<std::string>> string_list_state = nullptr
) {
    p21_ftxui_result result;
    p21_ftxui_handle *handle = new p21_ftxui_handle();
    handle->kind = P21FTXUIHandleKind::Component;
    handle->widget_kind = "ftxui.component";
    handle->component = std::move(component);
    handle->string_state = std::move(string_state);
    handle->bool_state = std::move(bool_state);
    handle->int_state = std::move(int_state);
    handle->string_list_state = std::move(string_list_state);
    result.handle = handle;
    result.error = nullptr;
    return result;
}

static p21_ftxui_result ok_target(bool interactive) {
    p21_ftxui_result result;
    p21_ftxui_handle *handle = new p21_ftxui_handle();
    handle->kind = P21FTXUIHandleKind::Target;
    handle->widget_kind = "ftxui.target";
    if (interactive) {
        handle->screen = new ScreenInteractive(ScreenInteractive::Fullscreen());
    }
    result.handle = handle;
    result.error = nullptr;
    return result;
}

static p21_ftxui_result ok_void(void) {
    p21_ftxui_result result;
    result.handle = nullptr;
    result.error = nullptr;
    return result;
}

static p21_ftxui_result make_error(const char *message) {
    p21_ftxui_result result;
    result.handle = nullptr;
    result.error = message;
    return result;
}

static p21_ftxui_handle *typed_handle(void *handle, P21FTXUIHandleKind kind) {
    auto *typed = static_cast<p21_ftxui_handle *>(handle);
    if (!typed || typed->kind != kind) {
        return nullptr;
    }
    return typed;
}

static Component component_from_handle(p21_ftxui_handle *child) {
    if (!child) {
        return nullptr;
    }
    if (child->kind == P21FTXUIHandleKind::Component && child->component) {
        return child->component;
    }
    if (child->kind == P21FTXUIHandleKind::Element && child->element) {
        Element element = child->element;
        return Renderer([element] {
            return element;
        });
    }
    return nullptr;
}

static p21_ftxui_handle *new_component_handle(void) {
    p21_ftxui_handle *handle = new p21_ftxui_handle();
    handle->kind = P21FTXUIHandleKind::Component;
    handle->widget_kind = "ftxui.component";
    return handle;
}

static std::string normalize_key_name(const char *name) {
    std::string value = name ? name : "";
    for (char &ch : value) {
        if (ch >= 'A' && ch <= 'Z') {
            ch = (char)(ch - 'A' + 'a');
        }
    }
    return value;
}

static bool event_to_key_name(Event event, std::string *out) {
    if (!out) {
        return false;
    }
    if (event == Event::Escape) {
        *out = "esc";
        return true;
    }
    if (event == Event::Return) {
        *out = "enter";
        return true;
    }
    if (event == Event::Tab) {
        *out = "tab";
        return true;
    }
    if (event == Event::ArrowUp) {
        *out = "up";
        return true;
    }
    if (event == Event::ArrowDown) {
        *out = "down";
        return true;
    }
    if (event == Event::ArrowLeft) {
        *out = "left";
        return true;
    }
    if (event == Event::ArrowRight) {
        *out = "right";
        return true;
    }
    if (event == Event::F1) {
        *out = "f1";
        return true;
    }
    if (event == Event::F2) {
        *out = "f2";
        return true;
    }
    if (event == Event::F3) {
        *out = "f3";
        return true;
    }
    if (event == Event::F4) {
        *out = "f4";
        return true;
    }
    if (event == Event::F5) {
        *out = "f5";
        return true;
    }
    if (event == Event::F6) {
        *out = "f6";
        return true;
    }
    if (event == Event::F7) {
        *out = "f7";
        return true;
    }
    if (event == Event::F8) {
        *out = "f8";
        return true;
    }
    if (event == Event::F9) {
        *out = "f9";
        return true;
    }
    if (event == Event::F10) {
        *out = "f10";
        return true;
    }
    if (event == Event::F11) {
        *out = "f11";
        return true;
    }
    if (event == Event::F12) {
        *out = "f12";
        return true;
    }
    return false;
}

static bool dispatch_key_binding(p21_ftxui_handle *handle, Event event) {
    std::string key_name;
    if (!handle || !event_to_key_name(event, &key_name)) {
        return false;
    }
    for (const auto &binding : handle->key_bindings) {
        if (binding.key == key_name && binding.callback) {
            binding.callback(binding.user_data, handle);
            return true;
        }
    }
    return false;
}

static bool append_renderable_element(Elements *elements, p21_ftxui_handle *child) {
    if (!elements || !child) {
        return false;
    }
    if (child->kind == P21FTXUIHandleKind::Element && child->element) {
        elements->push_back(child->element);
        return true;
    }
    if (child->kind == P21FTXUIHandleKind::Component && child->component) {
        Component component = child->component;
        elements->push_back(component->Render());
        return true;
    }
    return false;
}

static Color parse_color_name(const char *name) {
    std::string value = name ? name : "";
    for (char &ch : value) {
        if (ch >= 'A' && ch <= 'Z') {
            ch = (char)(ch - 'A' + 'a');
        }
    }

    if (value == "black") return Color::Black;
    if (value == "white") return Color::White;
    if (value == "red") return Color::Red;
    if (value == "green") return Color::Green;
    if (value == "blue") return Color::Blue;
    if (value == "yellow") return Color::Yellow;
    if (value == "cyan") return Color::Cyan;
    if (value == "magenta") return Color::Magenta;
    if (value == "gray" || value == "grey") return Color::GrayDark;
    if (value == "lightgray" || value == "lightgrey") return Color::GrayLight;
    if (value == "orange") return Color::Orange1;
    if (value == "purple") return Color::Purple;
    if (value == "pink") return Color::Pink1;
    if (value == "navy") return Color::DeepSkyBlue1;
    if (value == "teal") return Color::Cyan1;
    if (value == "lime") return Color::GreenLight;
    return Color::Default;
}

static p21_ftxui_result decorate_node(void *node_handle, const std::function<Element(Element)> &decorate) {
    auto *node = static_cast<p21_ftxui_handle *>(node_handle);
    if (!node) {
        return make_error("decorator requires a valid node");
    }
    if (node->kind == P21FTXUIHandleKind::Element && node->element) {
        return ok_element(decorate(node->element));
    }
    if (node->kind == P21FTXUIHandleKind::Component && node->component) {
        Component component = node->component;
        p21_ftxui_result result = ok_component(Renderer(component, [component, decorate] {
            return decorate(component->Render());
        }));
        if (result.handle) {
            static_cast<p21_ftxui_handle *>(result.handle)->widget_kind = node->widget_kind;
        }
        return result;
    }
    return make_error("decorator requires a valid node");
}

static Component container_component_from_list(void *items_handle, bool vertical) {
    auto *list = static_cast<p21_ftxui_handle_list *>(items_handle);
    ftxui::Components components;
    int i;
    if (!list) {
        return nullptr;
    }
    components.reserve(static_cast<size_t>(list->count));
    for (i = 0; i < list->count; i++) {
        auto *child = static_cast<p21_ftxui_handle *>(list->items[i]);
        Component component = component_from_handle(child);
        if (!component) {
            return nullptr;
        }
        components.push_back(component);
    }
    if (vertical) {
        return ftxui::Container::Vertical(std::move(components));
    }
    return ftxui::Container::Horizontal(std::move(components));
}

extern "C" p21_ftxui_result p21_ftxui_app_create(void) {
    return ok_target(false);
}

extern "C" p21_ftxui_result p21_ftxui_screen_interactive(void) {
    return ok_target(true);
}

extern "C" p21_ftxui_result p21_ftxui_text(const char *value) {
    return ok_element(ftxui::text(value ? value : ""));
}

extern "C" p21_ftxui_result p21_ftxui_dynamic_text(const char *value) {
    p21_ftxui_result result;
    std::shared_ptr<std::string> text_state = std::make_shared<std::string>(value ? value : "");
    p21_ftxui_handle *handle = new_component_handle();
    Component component = Renderer([text_state] {
        return ftxui::text(*text_state);
    });
    handle->component = component;
    handle->string_state = text_state;
    handle->initial_string_value = *text_state;
    handle->widget_kind = "ftxui.dynamic_text";
    result.handle = handle;
    result.error = nullptr;
    return result;
}

extern "C" p21_ftxui_result p21_ftxui_vbox(void *items_handle) {
    auto *list = static_cast<p21_ftxui_handle_list *>(items_handle);
    Elements elements;
    int i;
    if (!list) {
        return make_error("vbox requires a list of nodes");
    }
    elements.reserve(static_cast<size_t>(list->count));
    for (i = 0; i < list->count; i++) {
        auto *child = static_cast<p21_ftxui_handle *>(list->items[i]);
        if (!append_renderable_element(&elements, child)) {
            return make_error("vbox requires valid nodes");
        }
    }
    return ok_element(ftxui::vbox(std::move(elements)));
}

extern "C" p21_ftxui_result p21_ftxui_hbox(void *items_handle) {
    auto *list = static_cast<p21_ftxui_handle_list *>(items_handle);
    Elements elements;
    int i;
    if (!list) {
        return make_error("hbox requires a list of nodes");
    }
    elements.reserve(static_cast<size_t>(list->count));
    for (i = 0; i < list->count; i++) {
        auto *child = static_cast<p21_ftxui_handle *>(list->items[i]);
        if (!append_renderable_element(&elements, child)) {
            return make_error("hbox requires valid nodes");
        }
    }
    return ok_element(ftxui::hbox(std::move(elements)));
}

extern "C" p21_ftxui_result p21_ftxui_button(const char *label) {
    p21_ftxui_result result;
    std::shared_ptr<std::string> label_state = std::make_shared<std::string>(label ? label : "");
    std::shared_ptr<int> press_count = std::make_shared<int>(0);
    p21_ftxui_handle *handle = new_component_handle();
    Component component = ftxui::Button(label_state.get(), [handle, press_count] {
        (*press_count)++;
        if (handle->on_click) {
            handle->on_click(handle->on_click_user_data, handle);
        }
    }, ftxui::ButtonOption::Simple());
    handle->component = component;
    handle->string_state = label_state;
    handle->int_state = press_count;
    handle->widget_kind = "ftxui.button";
    result.handle = handle;
    result.error = nullptr;
    return result;
}

extern "C" p21_ftxui_result p21_ftxui_input(const char *value) {
    p21_ftxui_result result;
    std::shared_ptr<std::string> content = std::make_shared<std::string>(value ? value : "");
    p21_ftxui_handle *handle = new_component_handle();
    ftxui::InputOption option = ftxui::InputOption::Default();
    option.multiline = false;
    option.on_change = [handle] {
        if (handle->on_change) {
            handle->on_change(handle->on_change_user_data, handle);
        }
    };
    option.on_enter = [handle] {
        if (handle->on_enter) {
            handle->on_enter(handle->on_enter_user_data, handle);
        }
    };
    Component component = ftxui::Input(content.get(), option);
    handle->component = component;
    handle->string_state = content;
    handle->initial_string_value = *content;
    handle->widget_kind = "ftxui.input";
    result.handle = handle;
    result.error = nullptr;
    return result;
}

extern "C" p21_ftxui_result p21_ftxui_checkbox(const char *label, int checked) {
    p21_ftxui_result result;
    std::shared_ptr<std::string> label_state = std::make_shared<std::string>(label ? label : "");
    std::shared_ptr<bool> checked_state = std::make_shared<bool>(checked != 0);
    p21_ftxui_handle *handle = new_component_handle();
    Component component = ftxui::Checkbox(label_state.get(), checked_state.get(), {
        .on_change = [handle] {
            if (handle->on_change) {
                handle->on_change(handle->on_change_user_data, handle);
            }
        }
    });
    handle->component = component;
    handle->string_state = label_state;
    handle->bool_state = checked_state;
    handle->initial_bool_value = checked != 0;
    handle->widget_kind = "ftxui.checkbox";
    result.handle = handle;
    result.error = nullptr;
    return result;
}

extern "C" p21_ftxui_result p21_ftxui_menu(char **items, int count, int selected) {
    std::shared_ptr<std::vector<std::string>> entries = std::make_shared<std::vector<std::string>>();
    std::shared_ptr<int> selected_state = std::make_shared<int>(selected);
    p21_ftxui_result result;
    p21_ftxui_handle *handle = new_component_handle();
    int i;
    if (count < 0) {
        return make_error("menu requires a valid item count");
    }
    entries->reserve((size_t)count);
    for (i = 0; i < count; i++) {
        entries->push_back(items && items[i] ? items[i] : "");
    }
    Component component = ftxui::Menu(entries.get(), selected_state.get(), {
        .on_change = [handle] {
            if (handle->on_change) {
                handle->on_change(handle->on_change_user_data, handle);
            }
        }
    });
    handle->component = component;
    handle->int_state = selected_state;
    handle->string_list_state = entries;
    handle->initial_int_value = selected;
    handle->widget_kind = "ftxui.menu";
    result.handle = handle;
    result.error = nullptr;
    return result;
}

extern "C" p21_ftxui_result p21_ftxui_container_vertical(void *items_handle) {
    Component component = container_component_from_list(items_handle, true);
    if (!component) {
        return make_error("container_vertical requires valid renderable nodes");
    }
    return ok_component(component);
}

extern "C" p21_ftxui_result p21_ftxui_container_horizontal(void *items_handle) {
    Component component = container_component_from_list(items_handle, false);
    if (!component) {
        return make_error("container_horizontal requires valid renderable nodes");
    }
    return ok_component(component);
}

extern "C" p21_ftxui_result p21_ftxui_color(void *node_handle, const char *name) {
    Color color = parse_color_name(name);
    return decorate_node(node_handle, [color](Element element) {
        return element | ftxui::color(color);
    });
}

extern "C" p21_ftxui_result p21_ftxui_bg_color(void *node_handle, const char *name) {
    Color color = parse_color_name(name);
    return decorate_node(node_handle, [color](Element element) {
        return element | ftxui::bgcolor(color);
    });
}

extern "C" p21_ftxui_result p21_ftxui_bold(void *node_handle) {
    return decorate_node(node_handle, [](Element element) {
        return element | ftxui::bold;
    });
}

extern "C" void p21_ftxui_set_on_click(void *handle, p21_ftxui_event_callback callback, void *user_data) {
    auto *widget = typed_handle(handle, P21FTXUIHandleKind::Component);
    if (!widget) {
        return;
    }
    widget->on_click = callback;
    widget->on_click_user_data = user_data;
}

extern "C" void p21_ftxui_set_on_change(void *handle, p21_ftxui_event_callback callback, void *user_data) {
    auto *widget = typed_handle(handle, P21FTXUIHandleKind::Component);
    if (!widget) {
        return;
    }
    widget->on_change = callback;
    widget->on_change_user_data = user_data;
}

extern "C" void p21_ftxui_set_on_enter(void *handle, p21_ftxui_event_callback callback, void *user_data) {
    auto *widget = typed_handle(handle, P21FTXUIHandleKind::Component);
    if (!widget) {
        return;
    }
    widget->on_enter = callback;
    widget->on_enter_user_data = user_data;
}

extern "C" void p21_ftxui_set_on_key(void *handle, const char *key_name, p21_ftxui_event_callback callback, void *user_data) {
    auto *widget = typed_handle(handle, P21FTXUIHandleKind::Target);
    std::string normalized;
    if (!widget || !callback) {
        return;
    }
    normalized = normalize_key_name(key_name);
    for (auto &binding : widget->key_bindings) {
        if (binding.key == normalized) {
            binding.callback = callback;
            binding.user_data = user_data;
            return;
        }
    }
    p21_ftxui_handle::KeyBinding binding;
    binding.key = normalized;
    binding.callback = callback;
    binding.user_data = user_data;
    widget->key_bindings.push_back(std::move(binding));
}

extern "C" p21_ftxui_result p21_ftxui_border(void *node_handle) {
    auto *node = static_cast<p21_ftxui_handle *>(node_handle);
    if (!node) {
        return make_error("border requires a valid node");
    }
    if (node->kind == P21FTXUIHandleKind::Element && node->element) {
        return ok_element(ftxui::border(node->element));
    }
    if (node->kind == P21FTXUIHandleKind::Component && node->component) {
        Component component = node->component;
        return ok_component(Renderer(component, [component] {
            return component->Render() | ftxui::border;
        }));
    }
    return make_error("border requires a valid node");
}

extern "C" p21_ftxui_result p21_ftxui_render(void *app_handle, void *node_handle) {
    auto *target = static_cast<p21_ftxui_handle *>(app_handle);
    auto *node = static_cast<p21_ftxui_handle *>(node_handle);
    Element rendered_node;
    if (!target || target->kind != P21FTXUIHandleKind::Target) {
        return make_error("render requires a valid app or screen target");
    }
    if (!node) {
        return make_error("render requires a valid node");
    }

    target->element = Element();
    target->component = nullptr;

    if (node->kind == P21FTXUIHandleKind::Element && node->element) {
        target->element = node->element;
        rendered_node = node->element;
    } else if (node->kind == P21FTXUIHandleKind::Component && node->component) {
        target->component = node->component;
        rendered_node = node->component->Render();
    } else {
        return make_error("render requires a valid node");
    }

    auto screen = ftxui::Screen::Create(
        ftxui::Dimension::Full(),
        ftxui::Dimension::Fit(rendered_node)
    );
    Render(screen, rendered_node);
    target->rendered = screen.ToString();
    g_last_rendered_frame = target->rendered;
    return ok_void();
}

extern "C" p21_ftxui_result p21_ftxui_stop(void *app_handle) {
    auto *target = static_cast<p21_ftxui_handle *>(app_handle);
    if (!target || target->kind != P21FTXUIHandleKind::Target) {
        return make_error("stop requires a valid app or screen target");
    }
    if (target->screen) {
        auto exit_loop = target->screen->ExitLoopClosure();
        exit_loop();
    }
    return ok_void();
}

extern "C" p21_ftxui_result p21_ftxui_loop(void *app_handle) {
    auto *target = static_cast<p21_ftxui_handle *>(app_handle);
    if (!target || target->kind != P21FTXUIHandleKind::Target) {
        return make_error("loop requires a valid app or screen target");
    }

    if (isatty(STDIN_FILENO) && isatty(STDOUT_FILENO) &&
        (target->component || target->element)) {
        ScreenInteractive fallback = ScreenInteractive::Fullscreen();
        ScreenInteractive *screen = target->screen ? target->screen : &fallback;
        auto exit_loop = screen->ExitLoopClosure();
        Component component = target->component;
        if (!component) {
            Element element = target->element;
            component = Renderer([element] {
                return element;
            });
        }
        component |= ftxui::CatchEvent([&](Event event) {
            if (dispatch_key_binding(target, event)) {
                return true;
            }
            if (event == Event::Character('q') ||
                event == Event::Escape) {
                exit_loop();
                return true;
            }
            return false;
        });
        screen->Loop(component);
        return ok_void();
    }

    if (!target->rendered.empty()) {
        fputs(target->rendered.c_str(), stdout);
    } else if (!g_last_rendered_frame.empty()) {
        fputs(g_last_rendered_frame.c_str(), stdout);
    }
    return ok_void();
}

extern "C" int p21_ftxui_button_press_count(void *handle) {
    auto *button = typed_handle(handle, P21FTXUIHandleKind::Component);
    if (!button || !button->int_state) {
        return 0;
    }
    return *button->int_state;
}

extern "C" const char *p21_ftxui_widget_kind(void *handle) {
    auto *widget = static_cast<p21_ftxui_handle *>(handle);
    if (!widget) {
        return "";
    }
    return widget->widget_kind ? widget->widget_kind : "";
}

extern "C" const char *p21_ftxui_text_value(void *handle) {
    auto *text = typed_handle(handle, P21FTXUIHandleKind::Component);
    if (!text || !text->string_state) {
        return "";
    }
    return text->string_state->c_str();
}

extern "C" void p21_ftxui_set_text_value(void *handle, const char *value) {
    auto *text = typed_handle(handle, P21FTXUIHandleKind::Component);
    if (!text || !text->string_state) {
        return;
    }
    *text->string_state = value ? value : "";
}

extern "C" int p21_ftxui_button_was_pressed(void *handle) {
    return p21_ftxui_button_press_count(handle) > 0 ? 1 : 0;
}

extern "C" const char *p21_ftxui_input_value(void *handle) {
    auto *input = typed_handle(handle, P21FTXUIHandleKind::Component);
    if (!input || !input->string_state) {
        return "";
    }
    return input->string_state->c_str();
}

extern "C" int p21_ftxui_input_changed(void *handle) {
    auto *input = typed_handle(handle, P21FTXUIHandleKind::Component);
    if (!input || !input->string_state) {
        return 0;
    }
    return *input->string_state != input->initial_string_value ? 1 : 0;
}

extern "C" int p21_ftxui_checkbox_checked(void *handle) {
    auto *checkbox = typed_handle(handle, P21FTXUIHandleKind::Component);
    if (!checkbox || !checkbox->bool_state) {
        return 0;
    }
    return *checkbox->bool_state ? 1 : 0;
}

extern "C" int p21_ftxui_checkbox_changed(void *handle) {
    auto *checkbox = typed_handle(handle, P21FTXUIHandleKind::Component);
    if (!checkbox || !checkbox->bool_state) {
        return 0;
    }
    return ((*checkbox->bool_state ? 1 : 0) != checkbox->initial_bool_value) ? 1 : 0;
}

extern "C" int p21_ftxui_menu_selected(void *handle) {
    auto *menu = typed_handle(handle, P21FTXUIHandleKind::Component);
    if (!menu || !menu->int_state) {
        return 0;
    }
    return *menu->int_state;
}

extern "C" const char *p21_ftxui_menu_selected_label(void *handle) {
    auto *menu = typed_handle(handle, P21FTXUIHandleKind::Component);
    if (!menu || !menu->int_state || !menu->string_list_state) {
        return "";
    }
    if (*menu->int_state < 0 || *menu->int_state >= (int)menu->string_list_state->size()) {
        return "";
    }
    return (*menu->string_list_state)[(size_t)*menu->int_state].c_str();
}

extern "C" int p21_ftxui_menu_changed(void *handle) {
    auto *menu = typed_handle(handle, P21FTXUIHandleKind::Component);
    if (!menu || !menu->int_state) {
        return 0;
    }
    return *menu->int_state != menu->initial_int_value ? 1 : 0;
}
