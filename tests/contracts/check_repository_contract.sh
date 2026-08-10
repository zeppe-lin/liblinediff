#!/bin/sh
# SPDX-FileCopyrightText: 2026 Alexandr Savca
# SPDX-License-Identifier: GPL-3.0-or-later
set -eu

root=$1
fail()
{
  echo "repository-contract: $*" >&2
  exit 1
}

for required in \
  abi/liblinediff.exports \
  scripts/generate-elf-export-script.sh \
  ci/installed_consumer.cpp \
  ci/qualify-installed.sh \
  include/liblinediff/liblinediff.h \
  include/liblinediff/visibility.h \
  src/error.cpp \
  src/document.cpp \
  src/compare.cpp \
  src/render.cpp \
  tests/meson.build \
  HISTORY.md
 do
  [ -s "$root/$required" ] || fail "missing or empty $required"
 done

for directory in unit mechanism property integration header support contracts
 do
  [ -d "$root/tests/$directory" ] || fail "missing tests/$directory"
 done

if find "$root/tests" -maxdepth 1 -type f \( -name '*_test.cpp' -o -name '*_test.py' \) | grep . >/dev/null; then
  fail 'behavioral tests remain uncategorized at tests/ root'
fi

printf '%s\n' 'repository-contract: ok'
