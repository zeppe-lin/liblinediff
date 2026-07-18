public_inc = include_directories('../include')

liblinediff = library(
  'linediff',
  [
    'document.cpp',
  ],
  include_directories: public_inc,
  install: true,
  version: meson.project_version(),
  soversion: '0',
)

liblinediff_dep = declare_dependency(
  link_with: liblinediff,
  include_directories: public_inc,
)

meson.override_dependency('liblinediff', liblinediff_dep)

install_headers(
  '../include/liblinediff/liblinediff.h',
  '../include/liblinediff/error.h',
  '../include/liblinediff/document.h',
  subdir: 'liblinediff',
)

pkgconf.generate(
  liblinediff,
  name: 'liblinediff',
  filebase: 'liblinediff',
  description: 'Byte-preserving line document and diff library',
  subdirs: '.',
)
