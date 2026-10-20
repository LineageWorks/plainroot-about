#include <plainroot/i18n/i18n.h>

#include <array>
#include <cstring>
#include <iostream>

int main(int argc, char** argv) {
  if (argc != 6) {
    std::cerr << "usage: i18n_catalog_test LOCALE LANGUAGE EXPECTED_CLOSE "
                 "EXPECTED_FONT_ERROR ROOT\n";
    return 2;
  }

  std::array<char, 512> error{};
  plainroot_i18n_options_v1 options{};
  options.struct_size = sizeof(options);
  options.locale_name = argv[1];
  options.fallback_language_tag = "en-US";
  const auto initialized = plainroot_i18n_initialize_v1(
      &options, error.data(), error.size());
  if (initialized != PLAINROOT_I18N_RESULT_OK) {
    std::cerr << "FAIL: could not initialize " << argv[1] << ": "
              << error.data() << '\n';
    return 1;
  }

  const char* language_tag = plainroot_i18n_language_tag_v1();
  if (language_tag == nullptr || std::strcmp(language_tag, argv[2]) != 0) {
    std::cerr << "FAIL: expected language tag " << argv[2] << ", got "
              << (language_tag == nullptr ? "<null>" : language_tag) << '\n';
    return 1;
  }
  if (plainroot_i18n_bind_domain_v1("plainroot-about", argv[5], error.data(),
                                  error.size()) != PLAINROOT_I18N_RESULT_OK) {
    std::cerr << "FAIL: could not bind About catalog: " << error.data() << '\n';
    return 1;
  }

  const char* translated =
      plainroot_i18n_gettext_v1("plainroot-about", "Close");
  if (translated == nullptr || std::strcmp(translated, argv[3]) != 0) {
    std::cerr << "FAIL: expected localized Close label " << argv[3]
              << ", got " << (translated == nullptr ? "<null>" : translated)
              << '\n';
    return 1;
  }

  constexpr char font_error[] =
      "unable to resolve system fonts for the active language";
  translated = plainroot_i18n_gettext_v1("plainroot-about", font_error);
  if (translated == nullptr || std::strcmp(translated, argv[4]) != 0) {
    std::cerr << "FAIL: expected localized font error " << argv[4] << ", got "
              << (translated == nullptr ? "<null>" : translated) << '\n';
    return 1;
  }

  constexpr char missing_message[] = "A missing test catalog message";
  if (std::strcmp(plainroot_i18n_gettext_v1("plainroot-about", missing_message),
                  missing_message) != 0 ||
      std::strcmp(plainroot_i18n_gettext_v1("unbound-test-domain", "Close"),
                  "Close") != 0) {
    std::cerr << "FAIL: missing or unbound messages did not use source text\n";
    return 1;
  }
  return 0;
}
