#include "about_ui.hpp"

#include <plainroot/i18n/i18n.h>

#include <array>
#include <cstdlib>
#include <iostream>
#include <string_view>

namespace {

void require(bool ok, std::string_view message) {
  if (ok) return;
  std::cerr << "FAIL: " << message << '\n';
  std::exit(1);
}

struct Content {
  const plainroot_ui_widget* scroller = nullptr;
  const plainroot_ui_widget* paragraph = nullptr;
  const plainroot_ui_widget* close = nullptr;
};

void locate(const plainroot_ui_widget* widget, std::string_view close_name,
            Content& content) {
  plainroot_ui_accessibility_info_v1 info{};
  info.struct_size = sizeof(info);
  require(plainroot_ui_widget_accessibility_v1(widget, &info) ==
              PLAINROOT_UI_RESULT_OK, "read accessibility metadata");
  if (info.name_utf8 &&
      std::string_view(info.name_utf8, info.name_length) == close_name)
    content.close = widget;

  if (!content.paragraph && info.role == PLAINROOT_UI_WIDGET_RICH_TEXT)
    content.paragraph = widget;
  if (info.role == PLAINROOT_UI_WIDGET_SCROLL_AREA)
    content.scroller = widget;

  size_t count = 0;
  require(plainroot_ui_widget_accessibility_child_count_v1(widget, &count) ==
              PLAINROOT_UI_RESULT_OK, "read accessible children");
  for (size_t i = 0; i < count; ++i) {
    const plainroot_ui_widget* child = nullptr;
    require(plainroot_ui_widget_accessibility_child_at_v1(widget, i, &child) ==
                PLAINROOT_UI_RESULT_OK && child != nullptr, "read child");
    locate(child, close_name, content);
  }
}

void press(plainroot_ui_context* context, uint32_t key) {
  const plainroot_ui_event_v1 event{sizeof(event), PLAINROOT_UI_EVENT_KEY_DOWN,
                                   key, 0, 0, 0};
  uint8_t handled = 0;
  require(plainroot_ui_context_handle_event_v2(context, &event, &handled) ==
              PLAINROOT_UI_RESULT_OK && handled, "handle scroll key");
}

}  // namespace

int main(int argc, char** argv) {
  require(argc == 3, "pass the system locale and catalog directory");
  std::array<char, 512> error{};
  plainroot_i18n_options_v1 options{};
  options.struct_size = sizeof(options);
  options.locale_name = argv[1];
  require(plainroot_i18n_initialize_v1(&options, error.data(), error.size()) ==
              PLAINROOT_I18N_RESULT_OK, "initialize locale");
  require(plainroot_i18n_bind_domain_v1("plainroot-about", argv[2],
                                      error.data(), error.size()) ==
              PLAINROOT_I18N_RESULT_OK, "bind locale catalog");

  plainroot::about::AboutUi ui;
  std::string ui_error;
  const auto close = [](void*, plainroot_ui_widget*) {};
  const bool initialized = ui.initialize(
      "", plainroot_i18n_language_tag_v1(), close, nullptr, &ui_error);
  require(initialized, ui_error);
  const plainroot_ui_rect_v1 viewport{sizeof(viewport), 0, 0, 560, 420};
  require(plainroot_ui_context_layout_v1(ui.context(), &viewport) ==
              PLAINROOT_UI_RESULT_OK, "lay out the minimum window size");

  const char* close_name = plainroot_i18n_gettext_v1("plainroot-about", "Close");
  const plainroot_ui_widget* root = nullptr;
  require(plainroot_ui_context_get_accessibility_root_v1(ui.context(), &root) ==
              PLAINROOT_UI_RESULT_OK && root, "read About accessibility tree");
  Content content;
  locate(root, close_name, content);
  require(content.paragraph && content.close && content.scroller,
          "expose the complete project description and Close control");

  plainroot_ui_rect_v1 paragraph_bounds{};
  paragraph_bounds.struct_size = sizeof(paragraph_bounds);
  require(plainroot_ui_widget_visual_bounds_v1(content.paragraph,
                                               &paragraph_bounds) ==
              PLAINROOT_UI_RESULT_OK &&
              paragraph_bounds.height >= 32 &&
              paragraph_bounds.x >= 29 &&
              paragraph_bounds.x + paragraph_bounds.width <= viewport.width - 29,
          "wrap the description inside its horizontal padding");
  plainroot_ui_rect_v1 close_bounds{};
  close_bounds.struct_size = sizeof(close_bounds);
  require(plainroot_ui_widget_visual_bounds_v1(content.close, &close_bounds) ==
              PLAINROOT_UI_RESULT_OK &&
              close_bounds.x >= 29 &&
              close_bounds.x + close_bounds.width <= viewport.width - 29,
          "fit the complete Close button inside the viewport");

  require(plainroot_ui_widget_accessibility_perform_action_v1(
              const_cast<plainroot_ui_widget*>(content.scroller),
              PLAINROOT_UI_ACCESSIBILITY_ACTION_FOCUS) ==
              PLAINROOT_UI_RESULT_OK, "focus the overflowing page");
  press(ui.context(), PLAINROOT_UI_KEY_PAGE_DOWN);
  float x = 0, y = 0;
  require(plainroot_ui_scroll_area_get_offset_v1(content.scroller, &x, &y) ==
              PLAINROOT_UI_RESULT_OK && x == 0 && y > 0,
          "Page Down scrolls only vertically");
  press(ui.context(), PLAINROOT_UI_KEY_HOME);
  require(plainroot_ui_scroll_area_get_offset_v1(content.scroller, &x, &y) ==
              PLAINROOT_UI_RESULT_OK && x == 0 && y == 0,
          "Home returns the page to the top");
}
