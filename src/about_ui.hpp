#pragma once

#include <plainroot/ui/widgets.h>
#include <plainroot/toolkit/toolkit.h>

#include <string>
#include <string_view>
#include <vector>

namespace plainroot::about {

class AboutUi final {
 public:
  AboutUi() = default;
  ~AboutUi();
  AboutUi(const AboutUi&) = delete;
  AboutUi& operator=(const AboutUi&) = delete;

  bool initialize(const std::string& font_path, const char* language_tag,
                  plainroot_ui_button_activated_fn close_callback,
                  void* close_user_data, std::string* error);
  bool apply_theme_bundle(std::string_view json_utf8) noexcept;
  bool reset_theme() noexcept;
  plainroot_ui_context* context() const noexcept { return context_; }

 private:
  bool build(plainroot_ui_button_activated_fn close_callback,
             void* close_user_data, std::string* error);
  bool append(plainroot_ui_widget* parent, plainroot_ui_widget* child,
              std::string* error);
  bool add_label(plainroot_ui_widget* parent, const char* text,
                 uint32_t color_role, std::string* error);

  plainroot_ui_context* context_ = nullptr;
  plainroot_toolkit_app_bar* app_bar_ = nullptr;
};

}  // namespace plainroot::about
