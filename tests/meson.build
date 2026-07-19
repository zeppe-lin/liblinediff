if get_option('tests').allowed()
  test_environment = environment()
  test_environment.set('LC_ALL', 'C')

  document_test = executable(
    'document-test',
    'document_test.cpp',
    dependencies: liblinediff_dep,
    cpp_args: '-D_GLIBCXX_ASSERTIONS',
  )
  test(
    'parse byte-preserving line documents',
    document_test,
    env: test_environment,
    protocol: 'tap',
    suite: ['liblinediff', 'model'],
  )


  algorithm_test = executable(
    'algorithm-test',
    'algorithm_test.cpp',
    dependencies: liblinediff_dep,
    cpp_args: '-D_GLIBCXX_ASSERTIONS',
  )
  test(
    'compute canonical shortest edit scripts',
    algorithm_test,
    env: test_environment,
    protocol: 'tap',
    suite: ['liblinediff', 'algorithm'],
  )

  property_test = executable(
    'property-test',
    'property_test.cpp',
    dependencies: liblinediff_dep,
    cpp_args: '-D_GLIBCXX_ASSERTIONS',
  )
  test(
    'verify randomized scripts against LCS oracle',
    property_test,
    env: test_environment,
    protocol: 'tap',
    suite: ['liblinediff', 'algorithm', 'property'],
    timeout: 120,
  )


  unified_test = executable(
    'unified-test',
    'unified_test.cpp',
    dependencies: liblinediff_dep,
    cpp_args: '-D_GLIBCXX_ASSERTIONS',
  )
  test(
    'render timestamp-free unified diffs',
    unified_test,
    env: test_environment,
    protocol: 'tap',
    suite: ['liblinediff', 'render'],
  )

  unified_record_test = executable(
    'unified-record-test',
    'unified_record_test.cpp',
    dependencies: liblinediff_dep,
    cpp_args: '-D_GLIBCXX_ASSERTIONS',
  )
  test(
    'stream semantic unified diff records',
    unified_record_test,
    env: test_environment,
    protocol: 'tap',
    suite: ['liblinediff', 'render', 'api'],
  )

  unified_record_property_test = executable(
    'unified-record-property-test',
    'unified_record_property_test.cpp',
    dependencies: liblinediff_dep,
    cpp_args: '-D_GLIBCXX_ASSERTIONS',
  )
  test(
    'verify semantic unified record streams',
    unified_record_property_test,
    env: test_environment,
    protocol: 'tap',
    suite: ['liblinediff', 'render', 'property'],
    timeout: 120,
  )


  conflict_test = executable(
    'conflict-test',
    'conflict_test.cpp',
    dependencies: liblinediff_dep,
    cpp_args: '-D_GLIBCXX_ASSERTIONS',
  )
  test(
    'render literal two-way conflict blocks',
    conflict_test,
    env: test_environment,
    protocol: 'tap',
    suite: ['liblinediff', 'render'],
  )


  render_helper = executable(
    'render-helper',
    'render_helper.cpp',
    dependencies: liblinediff_dep,
  )

  patch_program = find_program(
    'patch',
    required: get_option('interop_tests'),
  )
  if patch_program.found()
    python = import('python').find_installation('python3')
    test(
      'apply generated unified diffs with patch',
      python,
      args: [
        meson.current_source_dir() / 'unified_patch_test.py',
        render_helper,
        patch_program,
      ],
      env: test_environment,
      suite: ['liblinediff', 'render', 'interop'],
      timeout: 120,
    )
  endif

  exhaustive_test = executable(
    'exhaustive-test',
    'exhaustive_test.cpp',
    dependencies: liblinediff_dep,
    cpp_args: '-D_GLIBCXX_ASSERTIONS',
  )
  test(
    'exhaust all small document pairs',
    exhaustive_test,
    env: test_environment,
    protocol: 'tap',
    suite: ['liblinediff', 'algorithm', 'exhaustive'],
    timeout: 120,
  )

  limits_test = executable(
    'limits-test',
    'limits_test.cpp',
    dependencies: liblinediff_dep,
    cpp_args: '-D_GLIBCXX_ASSERTIONS',
  )
  test(
    'enforce parsing and trace limits',
    limits_test,
    env: test_environment,
    protocol: 'tap',
    suite: ['liblinediff', 'limits'],
  )

  foreach header : [
    'error',
    'document',
    'edit_script',
    'compare',
    'render',
    'liblinediff',
  ]
    header_test = executable(
      'header-' + header + '-test',
      'header_' + header + '_test.cpp',
      dependencies: liblinediff_dep,
    )
    test(
      'compile ' + header + ' header independently',
      header_test,
      suite: ['liblinediff', 'api'],
    )
  endforeach
endif
