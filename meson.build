project(
  'lattice-about',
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

toolkit_dep = dependency('lattice-toolkit', version: '>= 0.2.0')
ui_dep = dependency('lattice-ui', version: '>= 0.3.0')
core_dep = dependency('lattice-core', version: '>= 0.1.0')

executable(
  'lattice-about',
  [
    'src/main.cpp',
    'src/about_ui.cpp',
  ],
  include_directories: include_directories('src'),
  dependencies: [toolkit_dep, ui_dep, core_dep],
  install: true,
)
