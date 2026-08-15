# SPDX-FileCopyrightText: 2026 Alexandr Savca <alexandr.savca89@gmail.com>
# SPDX-License-Identifier: GPL-3.0-or-later

public_inc = include_directories('../include')

elf_export_generator = find_program(
  meson.project_source_root() / 'scripts/generate-elf-export-script.sh',
)
export_script_name = 'liblinediff.exports.map'
export_script_path = meson.current_build_dir() / export_script_name
export_script = configure_file(
  input: '../abi/liblinediff.exports',
  output: export_script_name,
  command: [elf_export_generator, '@INPUT@'],
  capture: true,
)

liblinediff = library(
  'linediff',
  [
    'error.cpp',
    'document.cpp',
    'compare.cpp',
    'render.cpp',
  ],
  cpp_args: visibility_cpp_args + ['-DLINEDIFF_BUILDING_LIBRARY'],
  gnu_symbol_visibility: 'hidden',
  link_args: ['-Wl,--version-script=' + export_script_path],
  link_depends: [export_script],
  include_directories: public_inc,
  install: true,
  version: meson.project_version(),
  soversion: '0',
)

liblinediff_dep = declare_dependency(
  link_with: liblinediff,
  include_directories: public_inc,
  version: meson.project_version(),
)

meson.override_dependency('liblinediff', liblinediff_dep)

install_headers(
  '../include/liblinediff/liblinediff.h',
  '../include/liblinediff/visibility.h',
  '../include/liblinediff/error.h',
  '../include/liblinediff/document.h',
  '../include/liblinediff/edit_script.h',
  '../include/liblinediff/compare.h',
  '../include/liblinediff/render.h',
  subdir: 'liblinediff',
)

pkgconf.generate(
  liblinediff,
  name: 'liblinediff',
  filebase: 'liblinediff',
  description: 'Byte-preserving line document and diff library',
  subdirs: '.',
)
