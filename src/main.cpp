#include "about_ui.hpp"

#include <plainroot/core/log.hpp>
#include <plainroot/i18n/i18n.h>
#include <plainroot/settings/client.h>
#include <plainroot/toolkit/toolkit.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <stop_token>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

namespace {

#define _(message) plainroot_i18n_gettext_v1("plainroot-about", message)

class LoggingLifetime final {
 public:
  ~LoggingLifetime() { plainroot::core::logging::shutdown(); }
};

struct WindowBinding {
  plainroot_toolkit_window* window = nullptr;
};

struct ThemeWatch {
  plainroot_toolkit_application* application = nullptr;
  plainroot::about::AboutUi* ui = nullptr;
};

struct ThemeUpdate {
  plainroot::about::AboutUi* ui = nullptr;
  std::string bundle;
  bool reset_to_default = false;
};

void log(plainroot_log_level_v1 level, std::string_view component,
         std::string_view message);

std::filesystem::path theme_bundle_path(std::string_view id) {
  if (id.empty() || !std::all_of(id.begin(), id.end(), [](char value) {
        const auto byte = static_cast<unsigned char>(value);
        return (byte >= 'a' && byte <= 'z') || (byte >= 'A' && byte <= 'Z') ||
               (byte >= '0' && byte <= '9') || value == '-' || value == '_' ||
               value == '.' || value == ':';
      }))
    return {};
  const char* xdg_data = std::getenv("XDG_DATA_HOME");
  std::filesystem::path data_home;
  if (xdg_data != nullptr && xdg_data[0] == '/') {
    data_home = xdg_data;
  } else {
    const char* home = std::getenv("HOME");
    if (home == nullptr || home[0] != '/') return {};
    data_home = std::filesystem::path(home) / ".local" / "share";
  }
  return data_home / "plainroot" / "appearance" / "themes" /
         (std::string(id) + ".json");
}

bool read_theme_bundle(std::string_view id, std::string* contents) {
  if (contents == nullptr) return false;
  const auto path = theme_bundle_path(id);
  if (path.empty()) return false;
  std::ifstream file(path, std::ios::binary);
  if (!file) return false;
  file.seekg(0, std::ios::end);
  const auto size = file.tellg();
  if (size <= 0 || size > 1024 * 1024) return false;
  contents->resize(static_cast<std::size_t>(size));
  file.seekg(0, std::ios::beg);
  file.read(contents->data(), static_cast<std::streamsize>(contents->size()));
  return file.good() ||
         (file.eof() &&
          static_cast<std::size_t>(file.gcount()) == contents->size());
}

void apply_theme_update(void* data) {
  auto* update = static_cast<ThemeUpdate*>(data);
  if (update != nullptr && update->ui != nullptr &&
      (update->reset_to_default ? update->ui->reset_theme()
                                : update->ui->apply_theme_bundle(update->bundle)))
    return;
  log(PLAINROOT_LOG_LEVEL_WARN, "appearance",
      "unable to apply the selected PlainrootDE theme bundle");
}

void destroy_theme_update(void* data) {
  delete static_cast<ThemeUpdate*>(data);
}

void settings_changed(void* data, plainroot_settings_key_v1 key,
                      const char* value) {
  if (key != PLAINROOT_SETTINGS_KEY_ACTIVE_THEME || value == nullptr)
    return;
  auto* watch = static_cast<ThemeWatch*>(data);
  if (watch == nullptr || watch->application == nullptr || watch->ui == nullptr)
    return;
  try {
    auto update = std::make_unique<ThemeUpdate>();
    update->ui = watch->ui;
    update->reset_to_default = value[0] == '\0';
    if (!update->reset_to_default &&
        !read_theme_bundle(value, &update->bundle))
      return;
    if (plainroot_toolkit_application_post_v1(
            watch->application, apply_theme_update, update.get(),
            destroy_theme_update) == PLAINROOT_TOOLKIT_RESULT_OK)
      update.release();
  } catch (...) {
  }
}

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

  plainroot_settings_client* settings_client =
      plainroot_settings_client_create_v1(message.data(), message.size());
  ThemeWatch theme_watch{application, &ui};
  if (settings_client != nullptr) {
    std::array<char, 256> active_theme{};
    if (plainroot_settings_client_get_active_theme_v1(
            settings_client, active_theme.data(), active_theme.size(),
            message.data(), message.size()) == PLAINROOT_SETTINGS_RESULT_OK) {
      std::string bundle;
      if (read_theme_bundle(active_theme.data(), &bundle) &&
          !ui.apply_theme_bundle(bundle))
        log(PLAINROOT_LOG_LEVEL_WARN, "appearance",
            "unable to load the selected PlainrootDE theme");
    }
    (void)plainroot_settings_client_subscribe_changes_v1(
        settings_client, settings_changed, &theme_watch);
  } else {
    log(PLAINROOT_LOG_LEVEL_WARN, "settings",
        "settings service unavailable; using the built-in UI theme");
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
    if (settings_client != nullptr)
      plainroot_settings_client_destroy(settings_client);
    return 1;
  }
  window_binding.window = window;

  std::jthread settings_dispatcher;
  if (settings_client != nullptr) {
    settings_dispatcher = std::jthread(
        [settings_client](std::stop_token stop) {
          while (!stop.stop_requested()) {
            plainroot_settings_client_dispatch_v1(settings_client);
            std::this_thread::sleep_for(std::chrono::milliseconds(16));
          }
        });
  }

  const auto result = plainroot_toolkit_application_run_v1(
      application, message.data(), message.size());
  if (settings_dispatcher.joinable()) {
    settings_dispatcher.request_stop();
    settings_dispatcher.join();
  }
  if (result != PLAINROOT_TOOLKIT_RESULT_OK)
    log(PLAINROOT_LOG_LEVEL_ERROR, "application", message.data());
  else
    log(PLAINROOT_LOG_LEVEL_INFO, "application", "window closed");

  (void)plainroot_toolkit_window_destroy(window);
  plainroot_toolkit_application_destroy(application);
  if (settings_client != nullptr)
    plainroot_settings_client_destroy(settings_client);
  return result == PLAINROOT_TOOLKIT_RESULT_OK ? 0 : 1;
}
