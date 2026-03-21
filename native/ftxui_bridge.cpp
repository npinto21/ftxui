#include "ftxui_bridge.h"

#include <ftxui/dom/elements.hpp>
#include <ftxui/screen/screen.hpp>

#include <memory>
#include <string>
#include <utility>
#include <vector>

using ftxui::Element;
using ftxui::Elements;

enum class P21FTXUIHandleKind {
    Target,
    Element,
};

struct p21_ftxui_handle {
    P21FTXUIHandleKind kind = P21FTXUIHandleKind::Element;
    Element element;
    std::string rendered;
};

static std::string g_last_rendered_frame;

static p21_ftxui_result ok_element(Element element) {
    p21_ftxui_result result;
    p21_ftxui_handle *handle = new p21_ftxui_handle();
    handle->kind = P21FTXUIHandleKind::Element;
    handle->element = std::move(element);
    result.handle = handle;
    result.error = nullptr;
    return result;
}

static p21_ftxui_result ok_target(void) {
    p21_ftxui_result result;
    p21_ftxui_handle *handle = new p21_ftxui_handle();
    handle->kind = P21FTXUIHandleKind::Target;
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

extern "C" p21_ftxui_result p21_ftxui_app_create(void) {
    return ok_target();
}

extern "C" p21_ftxui_result p21_ftxui_screen_interactive(void) {
    return ok_target();
}

extern "C" p21_ftxui_result p21_ftxui_text(const char *value) {
    return ok_element(ftxui::text(value ? value : ""));
}

extern "C" p21_ftxui_result p21_ftxui_vbox(void *items_handle) {
    auto *list = static_cast<p21_ftxui_handle_list *>(items_handle);
    Elements elements;
    if (!list) {
        return make_error("vbox requires a list of elements");
    }
    elements.reserve(static_cast<size_t>(list->count));
    for (int i = 0; i < list->count; i++) {
        auto *child = static_cast<p21_ftxui_handle *>(list->items[i]);
        if (!child || child->kind != P21FTXUIHandleKind::Element || !child->element) {
            return make_error("vbox requires valid elements");
        }
        elements.push_back(child->element);
    }
    return ok_element(ftxui::vbox(std::move(elements)));
}

extern "C" p21_ftxui_result p21_ftxui_hbox(void *items_handle) {
    auto *list = static_cast<p21_ftxui_handle_list *>(items_handle);
    Elements elements;
    if (!list) {
        return make_error("hbox requires a list of elements");
    }
    elements.reserve(static_cast<size_t>(list->count));
    for (int i = 0; i < list->count; i++) {
        auto *child = static_cast<p21_ftxui_handle *>(list->items[i]);
        if (!child || child->kind != P21FTXUIHandleKind::Element || !child->element) {
            return make_error("hbox requires valid elements");
        }
        elements.push_back(child->element);
    }
    return ok_element(ftxui::hbox(std::move(elements)));
}

extern "C" p21_ftxui_result p21_ftxui_border(void *node_handle) {
    auto *node = static_cast<p21_ftxui_handle *>(node_handle);
    if (!node || node->kind != P21FTXUIHandleKind::Element || !node->element) {
        return make_error("border requires a valid node");
    }
    return ok_element(ftxui::border(node->element));
}

extern "C" p21_ftxui_result p21_ftxui_render(void *app_handle, void *node_handle) {
    auto *target = static_cast<p21_ftxui_handle *>(app_handle);
    auto *node = static_cast<p21_ftxui_handle *>(node_handle);
    if (!target || target->kind != P21FTXUIHandleKind::Target) {
        return make_error("render requires a valid app or screen target");
    }
    if (!node || node->kind != P21FTXUIHandleKind::Element || !node->element) {
        return make_error("render requires a valid node");
    }
    auto screen = ftxui::Screen::Create(
        ftxui::Dimension::Full(),
        ftxui::Dimension::Fit(node->element)
    );
    Render(screen, node->element);
    target->rendered = screen.ToString();
    g_last_rendered_frame = target->rendered;
    return ok_void();
}

extern "C" p21_ftxui_result p21_ftxui_loop(void *app_handle) {
    auto *target = static_cast<p21_ftxui_handle *>(app_handle);
    if (!target || target->kind != P21FTXUIHandleKind::Target) {
        return make_error("loop requires a valid app or screen target");
    }
    if (!target->rendered.empty()) {
        fputs(target->rendered.c_str(), stdout);
    } else if (!g_last_rendered_frame.empty()) {
        fputs(g_last_rendered_frame.c_str(), stdout);
    }
    return ok_void();
}
