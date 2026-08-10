#!/bin/sh
# SPDX-FileCopyrightText: 2026 Alexandr Savca
# SPDX-License-Identifier: GPL-3.0-or-later
set -eu

build_root=$1
version=$2
fail()
{
  echo "pkgconfig-metadata-contract: $*" >&2
  exit 1
}

pc=$(find "$build_root" -type f -name 'liblinediff.pc' -print | head -1)
[ -n "$pc" ] || fail 'generated liblinediff.pc not found'
grep -F "Version: $version" "$pc" >/dev/null || fail 'wrong pkg-config version'
grep -E '^Cflags:.*-I\$\{includedir\}(/\.)?([[:space:]]|$)' "$pc" >/dev/null ||
  fail 'pkg-config does not advertise the public include root'
if grep -E '^-?Cflags:.*includedir/liblinediff' "$pc" >/dev/null; then
  fail 'pkg-config incorrectly advertises the nested header directory'
fi

printf '%s\n' 'pkgconfig-metadata-contract: ok'
