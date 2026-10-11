#include "about_ui.hpp"

#include <plainroot/core/log.hpp>
#include <plainroot/i18n/i18n.h>
#include <plainroot/toolkit/toolkit.h>

#include <array>
#include <cstdio>
#include <filesystem>
#include <string>
#include <string_view>

namespace {

#define _(message) plainroot_i18n_gettext_v1("plainroot-about", message)

class LoggingLifetime final {
 public:
  ~LoggingLifetime() { plainroot::core::logging::shutdown(); }
};

struct WindowBinding {
  plainroot_toolkit_window* window = nullptr;
};

void close_window(void* data, plainroot_ui_widget*) {
  auto* binding = static_cast<WindowBinding*>(data);
  if (binding->window != nullptr)
    (void)plainroot_toolkit_window_request_close(binding->window);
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

void log(plainroot_log_level_v1 level, std::string_view component,
         std::string_view message) {
  (void)plainroot::core::logging::write(level, component, message);
}

}  // namespace

int main(int argc, char** argv) {
  std::string logging_error;
  if (plainroot::core::logging::configure(
          {"plainroot-about", PLAINROOT_LOG_LEVEL_INFO}, &logging_error) !=
      PLAINROOT_LOG_RESULT_OK) {
    std::fprintf(stderr, "plainroot-about: unable to configure logging: %s\n",
                 logging_error.c_str());
    return 1;
  }
  LoggingLifetime logging_lifetime;

  plainroot_i18n_options_v1 i18n_options{};
  i18n_options.struct_size = sizeof(i18n_options);
  std::array<char, 512> i18n_error{};
  const auto i18n_result = plainroot_i18n_initialize_v1(
      &i18n_options, i18n_error.data(), i18n_error.size());
  if (i18n_result != PLAINROOT_I18N_RESULT_OK) {
    log(PLAINROOT_LOG_LEVEL_ERROR, "i18n", i18n_error.data());
    return 1;
  }
  if (plainroot_i18n_bind_domain_v1("plainroot-about", nullptr,
                                  i18n_error.data(), i18n_error.size()) !=
      PLAINROOT_I18N_RESULT_OK) {
    log(PLAINROOT_LOG_LEVEL_ERROR, "i18n", i18n_error.data());
    return 1;
  }

  if (argc > 2 || (argc == 2 &&
                   (std::string_view(argv[1]) == "--help" ||
                    std::string_view(argv[1]) == "-h"))) {
    std::puts(_("Usage: plainroot-about [FONT_PATH]"));
    return argc > 2 ? 2 : 0;
  }
  const std::string font_path = argc == 2 ? argv[1] : default_font_path();
  if (font_path.empty()) {
    std::fprintf(stderr, "%s\n",
                 _("plainroot-about: no supported system font found; pass "
                   "FONT_PATH"));
    return 1;
  }

  log(PLAINROOT_LOG_LEVEL_INFO, "startup", "starting About PlainrootDE");
  const char* language_tag = plainroot_i18n_language_tag_v1();

  std::string error;
  WindowBinding window_binding;
  plainroot::about::AboutUi ui;
  if (!ui.initialize(font_path, language_tag, close_window, &window_binding,
                     &error)) {
    log(PLAINROOT_LOG_LEVEL_ERROR, "startup", error);
    return 1;
  }

  std::array<char, 512> message{};
  plainroot_toolkit_application_options_v1 app_options{};
  app_options.struct_size = sizeof(app_options);
  auto* application = plainroot_toolkit_application_create_v1(
      &app_options, message.data(), message.size());
  if (application == nullptr) {
    log(PLAINROOT_LOG_LEVEL_ERROR, "application", message.data());
    return 1;
  }

  plainroot_toolkit_window_options_v1 window_options{};
  window_options.struct_size = sizeof(window_options);
  window_options.title = _("About PlainrootDE");
  window_options.app_id = "org.plainroot.plainroot.about";
  window_options.initial_width = 840;
  window_options.initial_height = 720;
  window_options.minimum_width = 560;
  window_options.minimum_height = 420;
  window_options.ui_context = ui.context();
  window_options.clear_color[0] = 0.055F;
  window_options.clear_color[1] = 0.065F;
  window_options.clear_color[2] = 0.085F;
  window_options.clear_color[3] = 1.0F;

  plainroot_toolkit_window* window = nullptr;
  if (plainroot_toolkit_window_create_v1(
          application, &window_options, nullptr, nullptr, &window,
          message.data(), message.size()) != PLAINROOT_TOOLKIT_RESULT_OK) {
    log(PLAINROOT_LOG_LEVEL_ERROR, "window", message.data());
    plainroot_toolkit_application_destroy(application);
    return 1;
  }
  window_binding.window = window;

  const auto result = plainroot_toolkit_application_run_v1(
      application, message.data(), message.size());
  if (result != PLAINROOT_TOOLKIT_RESULT_OK)
    log(PLAINROOT_LOG_LEVEL_ERROR, "application", message.data());
  else
    log(PLAINROOT_LOG_LEVEL_INFO, "application", "window closed");

  (void)plainroot_toolkit_window_destroy(window);
  plainroot_toolkit_application_destroy(application);
  return result == PLAINROOT_TOOLKIT_RESULT_OK ? 0 : 1;
}
