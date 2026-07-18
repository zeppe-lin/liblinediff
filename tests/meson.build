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

  umbrella_header_test = executable(
    'umbrella-header-test',
    'umbrella_header_test.cpp',
    dependencies: liblinediff_dep,
  )
  test(
    'compile umbrella header',
    umbrella_header_test,
    suite: ['liblinediff', 'api'],
  )
endif
