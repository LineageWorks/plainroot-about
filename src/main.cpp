#include "about_ui.hpp"

#include <lattice/core/log.hpp>
#include <lattice/i18n/i18n.h>
#include <lattice/toolkit/toolkit.h>

#include <array>
#include <cstdio>
#include <filesystem>
#include <string>
#include <string_view>

namespace {

#define _(message) lattice_i18n_gettext_v1("lattice-about", message)

class LoggingLifetime final {
 public:
  ~LoggingLifetime() { lattice::core::logging::shutdown(); }
};

struct WindowBinding {
  lattice_toolkit_window* window = nullptr;
};

void close_window(void* data, lattice_ui_widget*) {
  auto* binding = static_cast<WindowBinding*>(data);
  if (binding->window != nullptr)
    (void)lattice_toolkit_window_request_close(binding->window);
}

std::string default_font_path() {
  constexpr std::array candidates{
      "/usr/share/fonts/TTF/DejaVuSans.ttf",
      "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
      "/usr/share/fonts/DejaVuSans.ttf",
      "/usr/share/fonts/liberation/LiberationSans-Regular.ttf",
  };
  for (const char* path : candidates)
    if (std::filesystem::is_regular_file(path)) return path;
  return {};
}

void log(lattice_log_level_v1 level, std::string_view component,
         std::string_view message) {
  (void)lattice::core::logging::write(level, component, message);
}

}  // namespace

int main(int argc, char** argv) {
  std::string logging_error;
  if (lattice::core::logging::configure(
          {"lattice-about", LATTICE_LOG_LEVEL_INFO}, &logging_error) !=
      LATTICE_LOG_RESULT_OK) {
    std::fprintf(stderr, "lattice-about: unable to configure logging: %s\n",
                 logging_error.c_str());
    return 1;
  }
  LoggingLifetime logging_lifetime;

  lattice_i18n_options_v1 i18n_options{};
  i18n_options.struct_size = sizeof(i18n_options);
  std::array<char, 512> i18n_error{};
  const auto i18n_result = lattice_i18n_initialize_v1(
      &i18n_options, i18n_error.data(), i18n_error.size());
  if (i18n_result != LATTICE_I18N_RESULT_OK) {
    log(LATTICE_LOG_LEVEL_ERROR, "i18n", i18n_error.data());
    return 1;
  }
  if (lattice_i18n_bind_domain_v1("lattice-about", nullptr,
                                  i18n_error.data(), i18n_error.size()) !=
      LATTICE_I18N_RESULT_OK) {
    log(LATTICE_LOG_LEVEL_ERROR, "i18n", i18n_error.data());
    return 1;
  }

  if (argc > 2 || (argc == 2 &&
                   (std::string_view(argv[1]) == "--help" ||
                    std::string_view(argv[1]) == "-h"))) {
    std::puts(_("Usage: lattice-about [FONT_PATH]"));
    return argc > 2 ? 2 : 0;
  }
  const std::string font_path = argc == 2 ? argv[1] : default_font_path();
  if (font_path.empty()) {
    std::fprintf(stderr, "%s\n",
                 _("lattice-about: no supported system font found; pass "
                   "FONT_PATH"));
    return 1;
  }

  log(LATTICE_LOG_LEVEL_INFO, "startup", "starting About Lattice Desktop");
  const char* language_tag = lattice_i18n_language_tag_v1();

  std::string error;
  WindowBinding window_binding;
  lattice::about::AboutUi ui;
  if (!ui.initialize(font_path, language_tag, close_window, &window_binding,
                     &error)) {
    log(LATTICE_LOG_LEVEL_ERROR, "startup", error);
    return 1;
  }

  std::array<char, 512> message{};
  lattice_toolkit_application_options_v1 app_options{};
  app_options.struct_size = sizeof(app_options);
  auto* application = lattice_toolkit_application_create_v1(
      &app_options, message.data(), message.size());
  if (application == nullptr) {
    log(LATTICE_LOG_LEVEL_ERROR, "application", message.data());
    return 1;
  }

  lattice_toolkit_window_options_v1 window_options{};
  window_options.struct_size = sizeof(window_options);
  window_options.title = _("About Lattice Desktop");
  window_options.app_id = "org.praxion.lattice.about";
  window_options.initial_width = 840;
  window_options.initial_height = 720;
  window_options.minimum_width = 560;
  window_options.minimum_height = 420;
  window_options.ui_context = ui.context();
  window_options.clear_color[0] = 0.055F;
  window_options.clear_color[1] = 0.065F;
  window_options.clear_color[2] = 0.085F;
  window_options.clear_color[3] = 1.0F;

  lattice_toolkit_window* window = nullptr;
  if (lattice_toolkit_window_create_v1(
          application, &window_options, nullptr, nullptr, &window,
          message.data(), message.size()) != LATTICE_TOOLKIT_RESULT_OK) {
    log(LATTICE_LOG_LEVEL_ERROR, "window", message.data());
    lattice_toolkit_application_destroy(application);
    return 1;
  }
  window_binding.window = window;

  const auto result = lattice_toolkit_application_run_v1(
      application, message.data(), message.size());
  if (result != LATTICE_TOOLKIT_RESULT_OK)
    log(LATTICE_LOG_LEVEL_ERROR, "application", message.data());
  else
    log(LATTICE_LOG_LEVEL_INFO, "application", "window closed");

  (void)lattice_toolkit_window_destroy(window);
  lattice_toolkit_application_destroy(application);
  return result == LATTICE_TOOLKIT_RESULT_OK ? 0 : 1;
}
