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
