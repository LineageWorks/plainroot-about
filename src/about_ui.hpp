#pragma once

#include <lattice/ui/widgets.h>

#include <string>
#include <vector>

namespace lattice::about {

class AboutUi final {
 public:
  AboutUi() = default;
  ~AboutUi();
  AboutUi(const AboutUi&) = delete;
  AboutUi& operator=(const AboutUi&) = delete;

  bool initialize(const std::string& font_path,
                  const char* language_tag,
                  lattice_ui_button_activated_fn close_callback,
                  void* close_user_data, std::string* error);
  lattice_ui_context* context() const noexcept { return context_; }

 private:
  bool build(lattice_ui_button_activated_fn close_callback,
             void* close_user_data, std::string* error);
  bool append(lattice_ui_widget* parent, lattice_ui_widget* child,
              std::string* error);
  bool add_label(lattice_ui_widget* parent, const char* text,
                 uint32_t color_role, std::string* error);

  std::vector<char> font_data_;
  lattice_ui_context* context_ = nullptr;
};

}  // namespace lattice::about
