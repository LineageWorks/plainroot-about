#include "about_ui.hpp"

#include <lattice/i18n/i18n.h>

#include <cstdio>
#include <cstddef>
#include <fstream>
#include <iterator>
#include <string_view>
#include <vector>

namespace lattice::about {
namespace {

#define _(message) lattice_i18n_gettext_v1("lattice-about", message)
#define _F(message) lattice_i18n_gettext_v1("lattice-about", message)

uint32_t length(const char* text) {
  return static_cast<uint32_t>(std::string_view(text).size());
}

void set_error(std::string* error, const char* message) {
  if (error != nullptr) *error = _(message);
}

void set_error_with_argument(std::string* error, const char* format,
                             const std::string& argument) {
  if (error == nullptr) return;
  const char* localized_format = format;
  const int formatted_length =
      std::snprintf(nullptr, 0, localized_format, argument.c_str());
  if (formatted_length < 0) {
    *error = localized_format;
    return;
  }
  std::vector<char> buffer(static_cast<std::size_t>(formatted_length) + 1);
  std::snprintf(buffer.data(), buffer.size(), localized_format,
                argument.c_str());
  error->assign(buffer.data(), static_cast<std::size_t>(formatted_length));
}

}  // namespace

AboutUi::~AboutUi() {
  if (context_ != nullptr) lattice_ui_context_destroy(context_);
}

bool AboutUi::initialize(const std::string& font_path,
                         const char* language_tag,
                         lattice_ui_button_activated_fn close_callback,
                         void* close_user_data, std::string* error) {
  std::ifstream font(font_path, std::ios::binary);
  if (!font) {
    // TRANSLATORS: %s is the path to a font file.
    set_error_with_argument(error,
                            _F("unable to open UI font: %s"), font_path);
    return false;
  }
  font_data_.assign(std::istreambuf_iterator<char>(font),
                    std::istreambuf_iterator<char>());
  if (font_data_.empty()) {
    set_error(error, "the UI font file is empty");
    return false;
  }

  lattice_ui_theme_v3 theme{};
  theme.struct_size = sizeof(theme);
  if (lattice_ui_theme_default_v3(LATTICE_UI_THEME_DARK, &theme) !=
      LATTICE_UI_RESULT_OK) {
    set_error(error, "unable to load the default UI theme");
    return false;
  }
  lattice_ui_context_options_v1 options_v1{};
  options_v1.struct_size = sizeof(options_v1);
  options_v1.font_data = font_data_.data();
  options_v1.font_data_size = font_data_.size();
  const std::string_view tag = language_tag == nullptr ? "" : language_tag;
  const auto separator = tag.find_first_of("-_");
  const auto language = tag.substr(0, separator);
  options_v1.text_direction = language == "ar" || language == "he"
      ? LATTICE_UI_TEXT_RTL : LATTICE_UI_TEXT_LTR;
  options_v1.language = language_tag;
  lattice_ui_context_options_v2 options_v2{};
  options_v2.struct_size = sizeof(options_v2);
  options_v2.base = options_v1;
  lattice_ui_context_options_v3 options_v3{};
  options_v3.struct_size = sizeof(options_v3);
  options_v3.base = options_v2;
  options_v3.theme = &theme.base;
  lattice_ui_context_options_v4 options_v4{};
  options_v4.struct_size = sizeof(options_v4);
  options_v4.base = options_v3;
  options_v4.theme = &theme;
  context_ = lattice_ui_context_create_v4(&options_v4);
  if (context_ == nullptr) {
    set_error(error, "unable to create the About Lattice Desktop UI");
    return false;
  }
  return build(close_callback, close_user_data, error);
}

bool AboutUi::append(lattice_ui_widget* parent, lattice_ui_widget* child,
                     std::string* error) {
  if (parent != nullptr && child != nullptr &&
      lattice_ui_widget_add_child_v1(parent, child) == LATTICE_UI_RESULT_OK)
    return true;
  set_error(error, "unable to assemble the About page");
  return false;
}

bool AboutUi::add_label(lattice_ui_widget* parent, const char* text,
                        uint32_t color_role, std::string* error) {
  auto* label = lattice_ui_label_create_v1(
      context_, text, length(text), color_role, 0.0F);
  return append(parent, label, error);
}

bool AboutUi::build(lattice_ui_button_activated_fn close_callback,
                    void* close_user_data, std::string* error) {
  auto* scroll = lattice_ui_scroll_area_create_v1(context_, 0.0F, 0.0F, 1.0F);
  auto* padding =
      lattice_ui_padding_create_v1(context_, 30.0F, 28.0F, 30.0F, 28.0F, 1.0F);
  auto* content = lattice_ui_box_create_v1(
      context_, LATTICE_UI_AXIS_VERTICAL, 14.0F, 1.0F);
  if (!append(scroll, padding, error) || !append(padding, content, error))
    return false;

  if (!add_label(content, _("Lattice Desktop"), LATTICE_UI_COLOR_ON_SURFACE_V3,
                 error) ||
      !add_label(content, _("A Wayland desktop for PraxionLinux."),
                 LATTICE_UI_COLOR_PRIMARY_V3, error) ||
      !add_label(content, _("About the project"),
                 LATTICE_UI_COLOR_ON_SURFACE_V3, error) ||
      !add_label(content,
                 _("Lattice Desktop is an open effort to build a cohesive "
                   "Linux desktop from focused, reusable components."),
                 LATTICE_UI_COLOR_ON_SURFACE_VARIANT_V3, error) ||
      !add_label(content,
                 _("The goal is a polished and adaptable daily environment, "
                   "with libraries that remain useful across different "
                   "applications."),
                 LATTICE_UI_COLOR_ON_SURFACE_VARIANT_V3, error) ||
      !add_label(content, _("What guides the project"),
                 LATTICE_UI_COLOR_ON_SURFACE_V3, error) ||
      !add_label(content,
                 _("Wayland-native: build on standard protocols and work "
                   "across compositors."),
                 LATTICE_UI_COLOR_ON_SURFACE_VARIANT_V3, error) ||
      !add_label(content,
                 _("Keyboard-first: make navigation work well without a "
                   "pointer."),
                 LATTICE_UI_COLOR_ON_SURFACE_VARIANT_V3, error) ||
      !add_label(content,
                 _("Composable: let applications create their own views and "
                   "higher-level controls."),
                 LATTICE_UI_COLOR_ON_SURFACE_VARIANT_V3, error) ||
      !add_label(content, _("A family of focused projects"),
                 LATTICE_UI_COLOR_ON_SURFACE_V3, error) ||
      !add_label(content,
                 _("lattice-wayland — display, window, output, and input APIs"),
                 LATTICE_UI_COLOR_ON_SURFACE_VARIANT_V3, error) ||
      !add_label(content,
                 _("lattice-render and lattice-gfx-vulkan — shared drawing "
                   "contracts and Vulkan rendering"),
                 LATTICE_UI_COLOR_ON_SURFACE_VARIANT_V3, error) ||
      !add_label(content,
                 _("lattice-ui and lattice-toolkit — reusable widgets and "
                   "application lifecycle"),
                 LATTICE_UI_COLOR_ON_SURFACE_VARIANT_V3, error) ||
      !add_label(content,
                 _("lattice-image — raster image decoding for desktop apps"),
                 LATTICE_UI_COLOR_ON_SURFACE_VARIANT_V3, error) ||
      !add_label(content, _("Lattice Desktop is in active development."),
                 LATTICE_UI_COLOR_ON_SURFACE_VARIANT_V3, error))
    return false;

  const char* close_label = _("Close");
  auto* close = lattice_ui_button_create_v1(
      context_, close_label, length(close_label), 0.0F, close_callback,
      close_user_data);
  if (!append(content, close, error)) return false;
  if (lattice_ui_context_set_root_v1(context_, scroll) != LATTICE_UI_RESULT_OK) {
    set_error(error, "unable to set the About page as the window content");
    return false;
  }
  return true;
}

}  // namespace lattice::about
