#include <lattice/i18n/i18n.h>

#include <array>
#include <cstring>
#include <iostream>

int main(int argc, char** argv) {
  if (argc != 5) {
    std::cerr << "usage: i18n_catalog_test LOCALE LANGUAGE EXPECTED ROOT\n";
    return 2;
  }

  std::array<char, 512> error{};
  lattice_i18n_options_v1 options{};
  options.struct_size = sizeof(options);
  options.locale_name = argv[1];
  options.fallback_language_tag = "en-US";
  const auto initialized = lattice_i18n_initialize_v1(
      &options, error.data(), error.size());
  if (initialized != LATTICE_I18N_RESULT_OK) {
    std::cerr << "FAIL: could not initialize " << argv[1] << ": "
              << error.data() << '\n';
    return 1;
  }

  const char* language_tag = lattice_i18n_language_tag_v1();
  if (language_tag == nullptr || std::strcmp(language_tag, argv[2]) != 0) {
    std::cerr << "FAIL: expected language tag " << argv[2] << ", got "
              << (language_tag == nullptr ? "<null>" : language_tag) << '\n';
    return 1;
  }
  if (lattice_i18n_bind_domain_v1("lattice-about", argv[4], error.data(),
                                  error.size()) != LATTICE_I18N_RESULT_OK) {
    std::cerr << "FAIL: could not bind About catalog: " << error.data() << '\n';
    return 1;
  }

  const char* translated =
      lattice_i18n_gettext_v1("lattice-about", "Close");
  if (translated == nullptr || std::strcmp(translated, argv[3]) != 0) {
    std::cerr << "FAIL: expected localized Close label " << argv[3]
              << ", got " << (translated == nullptr ? "<null>" : translated)
              << '\n';
    return 1;
  }

  constexpr char missing_message[] = "A missing test catalog message";
  if (std::strcmp(lattice_i18n_gettext_v1("lattice-about", missing_message),
                  missing_message) != 0 ||
      std::strcmp(lattice_i18n_gettext_v1("unbound-test-domain", "Close"),
                  "Close") != 0) {
    std::cerr << "FAIL: missing or unbound messages did not use source text\n";
    return 1;
  }
  return 0;
}
