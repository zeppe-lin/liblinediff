# SPDX-FileCopyrightText: 2026 Alexandr Savca <alexandr.savca89@gmail.com>
# SPDX-License-Identifier: GPL-3.0-or-later

sh = find_program('sh')
test_environment = environment()
test_environment.set('LC_ALL', 'C')
test_support_inc = include_directories('support')

unit_tests = [
  ['document', 'unit/document_test.cpp'],
  ['algorithm', 'unit/algorithm_test.cpp'],
  ['limits', 'unit/limits_test.cpp'],
  ['unified', 'unit/unified_test.cpp'],
  ['unified-record', 'unit/unified_record_test.cpp'],
  ['conflict', 'unit/conflict_test.cpp'],
]
foreach spec : unit_tests
  target = executable(
    spec[0] + '-test',
    spec[1],
    include_directories: test_support_inc,
    dependencies: liblinediff_dep,
    cpp_args: '-D_GLIBCXX_ASSERTIONS',
    install: false,
  )
  test(
    spec[0],
    target,
    env: test_environment,
    protocol: 'tap',
    suite: ['liblinediff', 'unit'],
  )
endforeach

mechanism_test = executable(
  'document-file-test',
  'mechanism/document_file_test.cpp',
  include_directories: test_support_inc,
  dependencies: liblinediff_dep,
  cpp_args: '-D_GLIBCXX_ASSERTIONS',
  install: false,
)
test(
  'document-file',
  mechanism_test,
  env: test_environment,
  protocol: 'tap',
  suite: ['liblinediff', 'mechanism'],
)

property_tests = [
  ['property', 'property/property_test.cpp'],
  ['exhaustive', 'property/exhaustive_test.cpp'],
  ['unified-record-property', 'property/unified_record_property_test.cpp'],
]
foreach spec : property_tests
  target = executable(
    spec[0] + '-test',
    spec[1],
    include_directories: test_support_inc,
    dependencies: liblinediff_dep,
    cpp_args: '-D_GLIBCXX_ASSERTIONS',
    install: false,
  )
  test(
    spec[0],
    target,
    env: test_environment,
    protocol: 'tap',
    suite: ['liblinediff', 'property'],
    timeout: 120,
  )
endforeach

render_helper = executable(
  'render-helper',
  'integration/render_helper.cpp',
  dependencies: liblinediff_dep,
  install: false,
)

patch_program = find_program(
  'patch',
  required: get_option('interop_tests'),
)
if patch_program.found()
  python = import('python').find_installation('python3')
  test(
    'unified-patch-interop',
    python,
    args: [
      meson.current_source_dir() / 'integration/unified_patch_test.py',
      render_helper,
      patch_program,
    ],
    env: test_environment,
    suite: ['liblinediff', 'integration', 'interop'],
    timeout: 120,
  )
endif

foreach header : [
  'visibility',
  'error',
  'document',
  'edit_script',
  'compare',
  'render',
  'liblinediff',
]
  test_src = configure_file(
    input: 'header/header_test.cpp.in',
    output: 'header_' + header + '_test.cpp',
    configuration: { 'HEADER': header },
  )

  header_test = executable(
    'header-' + header + '-test',
    test_src,
    dependencies: liblinediff_dep,
    install: false,
  )
  test(
    'public-header-' + header,
    header_test,
    suite: ['liblinediff', 'header'],
  )
endforeach

if library_kind == 'shared'
  nm = find_program('nm')
  test(
    'abi-surface',
    sh,
    args: [
      meson.current_source_dir() / 'contracts/check_abi_surface.sh',
      nm.full_path(),
      liblinediff.full_path(),
      meson.project_source_root() / 'abi/liblinediff.exports',
    ],
    suite: ['liblinediff', 'contract'],
  )
endif

foreach contract : [
  'ci_qualification_source',
  'documentation_source',
  'doxygen_contract',
  'repository_contract',
  'test_layout',
]
  test(
    contract.replace('_', '-'),
    sh,
    args: [
      meson.current_source_dir() / ('contracts/check_' + contract + '.sh'),
      meson.project_source_root(),
    ],
    suite: ['liblinediff', 'contract'],
  )
endforeach

test(
  'pkgconfig-metadata',
  sh,
  args: [
    meson.current_source_dir() / 'contracts/check_pkgconfig_metadata.sh',
    meson.project_build_root(),
    meson.project_version(),
  ],
  suite: ['liblinediff', 'contract'],
)
