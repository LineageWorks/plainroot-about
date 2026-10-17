#include "about_ui.hpp"

#include <plainroot/i18n/i18n.h>

#include <cstdio>
#include <cstddef>
#include <string_view>

namespace plainroot::about {
namespace {

#define _(message) plainroot_i18n_gettext_v1("plainroot-about", message)

uint32_t length(const char* text) {
  return static_cast<uint32_t>(std::string_view(text).size());
}

void set_error(std::string* error, const char* message) {
  if (error != nullptr) *error = _(message);
}

}  // namespace

AboutUi::~AboutUi() {
  if (app_bar_ != nullptr) plainroot_toolkit_app_bar_destroy(app_bar_);
  if (context_ != nullptr) plainroot_ui_context_destroy(context_);
}

bool AboutUi::apply_theme_bundle(std::string_view json_utf8) noexcept {
  if (context_ == nullptr || json_utf8.empty()) return false;
  plainroot_ui_theme_v3 theme{};
  theme.struct_size = sizeof(theme);
  if (plainroot_ui_theme_parse_json_v1(json_utf8.data(), json_utf8.size(),
                                       &theme) != PLAINROOT_UI_RESULT_OK)
    return false;
  return plainroot_ui_context_set_theme_v3(context_, &theme) ==
         PLAINROOT_UI_RESULT_OK;
}

bool AboutUi::reset_theme() noexcept {
  if (context_ == nullptr) return false;
  plainroot_ui_theme_v3 theme{};
  theme.struct_size = sizeof(theme);
  if (plainroot_ui_theme_default_v3(PLAINROOT_UI_THEME_DARK, &theme) !=
      PLAINROOT_UI_RESULT_OK)
    return false;
  return plainroot_ui_context_set_theme_v3(context_, &theme) ==
         PLAINROOT_UI_RESULT_OK;
}

bool AboutUi::initialize(const std::string& font_path,
                         const char* language_tag,
                         plainroot_ui_button_activated_fn close_callback,
                         void* close_user_data, std::string* error) {
  plainroot_ui_theme_v3 theme{};
  theme.struct_size = sizeof(theme);
  if (plainroot_ui_theme_default_v3(PLAINROOT_UI_THEME_DARK, &theme) !=
      PLAINROOT_UI_RESULT_OK) {
    set_error(error, "unable to load the default UI theme");
    return false;
  }
  plainroot_ui_context_options_v1 options_v1{};
  options_v1.struct_size = sizeof(options_v1);
  options_v1.font_data = nullptr;
  options_v1.font_data_size = 0;
  options_v1.text_direction =
      plainroot_i18n_get_layout_direction_for_tag_v1(language_tag) ==
              PLAINROOT_I18N_LAYOUT_DIRECTION_RTL
          ? PLAINROOT_UI_TEXT_RTL
          : PLAINROOT_UI_TEXT_LTR;
  options_v1.language = language_tag;
  plainroot_ui_context_options_v2 options_v2{};
  options_v2.struct_size = sizeof(options_v2);
  options_v2.base = options_v1;
  plainroot_ui_context_options_v3 options_v3{};
  options_v3.struct_size = sizeof(options_v3);
  options_v3.base = options_v2;
  options_v3.theme = &theme.base;
  plainroot_ui_context_options_v4 options_v4{};
  options_v4.struct_size = sizeof(options_v4);
  options_v4.base = options_v3;
  options_v4.theme = &theme;
  plainroot_toolkit_font_resolver_options_v1 font_options{};
  font_options.struct_size = sizeof(font_options);
  font_options.language = language_tag;
  font_options.font_file_utf8 = font_path.empty() ? nullptr : font_path.c_str();
  auto* fonts = plainroot_toolkit_font_set_create_v1(&font_options);
  if (fonts == nullptr) {
    set_error(error, "unable to resolve system fonts for the active language");
    return false;
  }
  plainroot_ui_context_options_v5 options_v5{};
  options_v5.struct_size = sizeof(options_v5);
  options_v5.base = options_v4;
  context_ = plainroot_toolkit_ui_context_create_with_fonts_v1(fonts,
                                                                &options_v5);
  plainroot_toolkit_font_set_destroy(fonts);
  if (context_ == nullptr) {
    set_error(error, "unable to create the About PlainrootDE UI");
    return false;
  }
  return build(close_callback, close_user_data, error);
}

bool AboutUi::append(plainroot_ui_widget* parent, plainroot_ui_widget* child,
                     std::string* error) {
  if (parent != nullptr && child != nullptr &&
      plainroot_ui_widget_add_child_v1(parent, child) == PLAINROOT_UI_RESULT_OK)
    return true;
  set_error(error, "unable to assemble the About page");
  return false;
}

bool AboutUi::add_label(plainroot_ui_widget* parent, const char* text,
                        uint32_t color_role, std::string* error) {
  auto* label = plainroot_ui_label_create_v1(
      context_, text, length(text), color_role, 0.0F);
  return append(parent, label, error);
}

bool AboutUi::build(plainroot_ui_button_activated_fn close_callback,
                    void* close_user_data, std::string* error) {
  const char* title = _("About PlainrootDE");
  plainroot_toolkit_app_bar_options_v1 app_bar_options{};
  app_bar_options.struct_size = sizeof(app_bar_options);
  app_bar_options.title_utf8 = title;
  app_bar_options.title_length = length(title);
  if (plainroot_toolkit_app_bar_create_v1(context_, &app_bar_options,
                                           &app_bar_) !=
      PLAINROOT_TOOLKIT_RESULT_OK) {
    set_error(error, "unable to assemble the About page");
    return false;
  }
  auto* screen = plainroot_ui_box_create_v1(
      context_, PLAINROOT_UI_AXIS_VERTICAL, 0.0F, 1.0F);
  auto* scroll = plainroot_ui_scroll_area_create_v1(context_, 0.0F, 0.0F, 1.0F);
  auto* padding =
      plainroot_ui_padding_create_v1(context_, 30.0F, 28.0F, 30.0F, 28.0F, 1.0F);
  auto* content = plainroot_ui_box_create_v1(
      context_, PLAINROOT_UI_AXIS_VERTICAL, 14.0F, 1.0F);
  if (!append(screen, plainroot_toolkit_app_bar_get_widget_v1(app_bar_), error) ||
      !append(screen, scroll, error) || !append(scroll, padding, error) ||
      !append(padding, content, error))
    return false;

  if (!add_label(content, _("A Wayland desktop for PlainrootOS."),
                 PLAINROOT_UI_COLOR_PRIMARY_V3, error) ||
      !add_label(content, _("About the project"),
                 PLAINROOT_UI_COLOR_ON_SURFACE_V3, error) ||
      !add_label(content,
                 _("PlainrootDE is an open effort to build a cohesive "
                   "Linux desktop from focused, reusable components."),
                 PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error) ||
      !add_label(content,
                 _("The goal is a polished and adaptable daily environment, "
                   "with libraries that remain useful across different "
                   "applications."),
                 PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error) ||
      !add_label(content, _("What guides the project"),
                 PLAINROOT_UI_COLOR_ON_SURFACE_V3, error) ||
      !add_label(content,
                 _("Wayland-native: build on standard protocols and work "
                   "across compositors."),
                 PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error) ||
      !add_label(content,
                 _("Keyboard-first: make navigation work well without a "
                   "pointer."),
                 PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error) ||
      !add_label(content,
                 _("Composable: let applications create their own views and "
                   "higher-level controls."),
                 PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error) ||
      !add_label(content, _("A family of focused projects"),
                 PLAINROOT_UI_COLOR_ON_SURFACE_V3, error) ||
      !add_label(content,
                 _("plainroot-wayland — display, window, output, and input APIs"),
                 PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error) ||
      !add_label(content,
                 _("plainroot-render and plainroot-gfx-vulkan — shared drawing "
                   "contracts and Vulkan rendering"),
                 PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error) ||
      !add_label(content,
                 _("plainroot-ui and plainroot-toolkit — reusable widgets and "
                   "application lifecycle"),
                 PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error) ||
      !add_label(content,
                 _("plainroot-image — raster image decoding for desktop apps"),
                 PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error) ||
      !add_label(content, _("PlainrootDE is in active development."),
                 PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error))
    return false;

  const char* close_label = _("Close");
  auto* close = plainroot_ui_button_create_v1(
      context_, close_label, length(close_label), 0.0F, close_callback,
      close_user_data);
  if (!append(content, close, error)) return false;
  if (plainroot_ui_context_set_root_v1(context_, screen) != PLAINROOT_UI_RESULT_OK) {
    set_error(error, "unable to set the About page as the window content");
    return false;
  }
  return true;
}

}  // namespace plainroot::about
