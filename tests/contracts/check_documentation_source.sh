#!/bin/sh
# SPDX-FileCopyrightText: 2026 Alexandr Savca
# SPDX-License-Identifier: GPL-3.0-or-later
set -eu

root=$1
fail()
{
  echo "documentation-source-contract: $*" >&2
  exit 1
}

for doc in README.md DESIGN.md TESTING.md man/liblinediff.3.scdoc
 do
  [ -s "$root/$doc" ] || fail "missing $doc"
 done

grep -F 'frontier and backtracking' "$root/DESIGN.md" >/dev/null ||
  fail 'design does not define trace-memory ownership'
grep -F 'installed pkg-config client' "$root/TESTING.md" >/dev/null ||
  fail 'testing doctrine omits installed-consumer qualification'
grep -F 'ci/qualify-installed.sh' "$root/TESTING.md" >/dev/null ||
  fail 'installed-consumer claim is not tied to its executable qualification'
grep -F 'saturates at the available document bounds' "$root/README.md" >/dev/null ||
  fail 'README does not define oversized context behavior'

printf '%s\n' 'documentation-source-contract: ok'
