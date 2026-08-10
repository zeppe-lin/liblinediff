#!/bin/sh
# SPDX-FileCopyrightText: 2026 Alexandr Savca
# SPDX-License-Identifier: GPL-3.0-or-later
set -eu

root=$1
workflow=$root/.github/workflows/build.yml
fail()
{
  echo "ci-qualification-source-contract: $*" >&2
  exit 1
}

for token in \
  gcc-shared gcc-static clang-shared clang-static \
  'b_sanitize=address,undefined' \
  'interop_tests=enabled' \
  'ci/qualify-installed.sh' \
  'DESTDIR=' \
  'doxygen Doxyfile'
 do
  grep -F "$token" "$workflow" >/dev/null || fail "CI omits $token"
 done

printf '%s\n' 'ci-qualification-source-contract: ok'
