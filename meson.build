project(
  'plainroot-about',
  'cpp',
  version: '0.1.0',
  license: 'GPL-3.0-or-later',
  license_files: ['LICENSE'],
  meson_version: '>= 1.3.0',
  default_options: [
    'warning_level=3',
    'cpp_std=c++23',
    'default_library=shared',
  ],
)

toolkit_dep = dependency('plainroot-toolkit', version: '>= 0.14.0')
ui_dep = dependency('plainroot-ui', version: '>= 0.6.0')
core_dep = dependency('plainroot-core', version: '>= 0.1.0')
i18n_dep = dependency('plainroot-i18n', version: '>= 0.1.0')
settings_client_dep = dependency('plainroot-settings-client', version: '>= 0.1.0')

subdir('po')

executable(
  'plainroot-about',
  [
    'src/main.cpp',
    'src/about_ui.cpp',
  ],
  include_directories: include_directories('src'),
  dependencies: [toolkit_dep, ui_dep, core_dep, i18n_dep,
                 settings_client_dep],
  install: true,
)

subdir('tests')
