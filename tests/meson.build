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
)

catalog_root = meson.project_build_root() / 'po'
foreach locale_case : [
  ['de', 'de_DE.UTF-8', 'de-DE', 'Schließen'],
  ['ru', 'ru_RU.UTF-8', 'ru-RU', 'Закрыть'],
  ['ar', 'ar_EG.UTF-8', 'ar-EG', 'إغلاق'],
  ['he', 'he_IL.UTF-8', 'he-IL', 'סגירה'],
]
  test(
    'About gettext runtime ' + locale_case[0],
    i18n_catalog_test,
    args: [locale_case[1], locale_case[2], locale_case[3], catalog_root],
    env: ['LANGUAGE=' + locale_case[0]],
  )
endforeach
