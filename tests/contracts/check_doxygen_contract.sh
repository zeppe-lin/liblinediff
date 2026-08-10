#!/bin/sh
# SPDX-FileCopyrightText: 2026 Alexandr Savca
# SPDX-License-Identifier: GPL-3.0-or-later
set -eu

root=$1
fail()
{
  echo "doxygen-contract: $*" >&2
  exit 1
}

version=$(sed -n "s/^[[:space:]]*version: '\([^']*\)'.*/\1/p" "$root/meson.build" | head -1)
[ -n "$version" ] || fail 'cannot read Meson project version'
grep -E "^PROJECT_NUMBER[[:space:]]*=[[:space:]]*$version$" "$root/Doxyfile" >/dev/null ||
  fail 'Doxygen project version differs from Meson'
grep -E '^WARN_AS_ERROR[[:space:]]*=[[:space:]]*FAIL_ON_WARNINGS$' "$root/Doxyfile" >/dev/null ||
  fail 'Doxygen warnings are not fatal'
grep -E '^INPUT[[:space:]]*=.*include/liblinediff.*README.md.*DESIGN.md' "$root/Doxyfile" >/dev/null ||
  fail 'Doxygen input surface is incomplete'

printf '%s\n' 'doxygen-contract: ok'
