python = find_program('python3')
msgfmt = find_program('msgfmt')

test(
  'About catalog completeness and format checks',
  python,
  args: [
    meson.current_source_dir() / 'check_catalogs.py',
    meson.current_source_dir() / '../po',
    msgfmt.full_path(),
  ],
)

i18n_catalog_test = executable(
  'plainroot-about-i18n-tests',
  'i18n_catalog_test.cpp',
  dependencies: i18n_dep,
  build_by_default: get_option('build_tests'),
)

catalog_root = meson.project_build_root() / 'po'
foreach locale_case : [
  [
    'de', 'de_DE.UTF-8', 'de-DE', 'Schließen',
    'Die passenden Systemschriften für die aktive Sprache konnten nicht ermittelt werden.',
  ],
  [
    'ru', 'ru_RU.UTF-8', 'ru-RU', 'Закрыть',
    'Не удалось определить системные шрифты для текущего языка.',
  ],
  [
    'ar', 'ar_EG.UTF-8', 'ar-EG', 'إغلاق',
    'تعذّر العثور على خطوط النظام المناسبة للغة الحالية.',
  ],
  [
    'he', 'he_IL.UTF-8', 'he-IL', 'סגירה',
    'לא ניתן לאתר את גופני המערכת המתאימים לשפה הפעילה.',
  ],
]
  test(
    'About gettext runtime ' + locale_case[0],
    i18n_catalog_test,
    args: [
      locale_case[1], locale_case[2], locale_case[3], locale_case[4], catalog_root,
    ],
    env: ['LANGUAGE=' + locale_case[0]],
  )
endforeach

about_layout_test = executable(
  'plainroot-about-layout-test',
  ['about_layout_test.cpp', '../src/about_ui.cpp'],
  include_directories: include_directories('../src'),
  dependencies: [toolkit_dep, ui_dep, i18n_dep],
  build_by_default: get_option('build_tests'),
)

foreach layout_case : [
  ['en', 'en_US.UTF-8'],
  ['ar', 'ar_EG.UTF-8'],
  ['he', 'he_IL.UTF-8'],
]
  test(
    'About narrow layout and keyboard scroll ' + layout_case[0],
    about_layout_test,
    args: [layout_case[1], catalog_root],
    env: ['LANGUAGE=' + layout_case[0]],
  )
endforeach
