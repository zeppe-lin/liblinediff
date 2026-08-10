#!/bin/sh
# SPDX-FileCopyrightText: 2026 Alexandr Savca
# SPDX-License-Identifier: GPL-3.0-or-later
set -eu

root=$1
meson=$root/tests/meson.build
fail()
{
  echo "test-layout-contract: $*" >&2
  exit 1
}

for suite in unit mechanism property integration header contract
 do
  grep -F "'$suite'" "$meson" >/dev/null || fail "Meson does not register $suite coverage"
 done

for source in \
  unit/document_test.cpp \
  unit/algorithm_test.cpp \
  unit/limits_test.cpp \
  unit/unified_test.cpp \
  mechanism/document_file_test.cpp \
  property/property_test.cpp \
  property/exhaustive_test.cpp \
  integration/unified_patch_test.py \
  support/test_support.h
 do
  [ -s "$root/tests/$source" ] || fail "missing tests/$source"
 done

printf '%s\n' 'test-layout-contract: ok'
