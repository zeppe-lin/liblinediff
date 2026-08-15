#!/bin/sh
# SPDX-FileCopyrightText: 2026 Alexandr Savca <alexandr.savca89@gmail.com>
# SPDX-License-Identifier: GPL-3.0-or-later

set -eu

if [ "$#" -ne 2 ]; then
  echo "usage: $0 SYSROOT shared|static" >&2
  exit 2
fi

sysroot=$1
mode=$2
case $mode in
  shared|static) ;;
  *) echo "qualify-installed: invalid link mode: $mode" >&2; exit 2 ;;
esac

: "${CXX:=c++}"
pcdir=$sysroot/usr/lib/pkgconfig
[ -s "$pcdir/liblinediff.pc" ] || {
  echo 'qualify-installed: staged pkg-config metadata missing' >&2
  exit 1
}

export PKG_CONFIG_PATH=$pcdir
export PKG_CONFIG_SYSROOT_DIR=$sysroot

out=${TMPDIR:-/tmp}/liblinediff-installed-consumer-$$
trap 'rm -f "$out"' EXIT HUP INT TERM

if [ "$mode" = static ]; then
  # pkg-config output is intentionally shell-split into compiler arguments.
  # shellcheck disable=SC2046
  "$CXX" -std=c++17 -Wall -Wextra -Wpedantic -Werror \
    $(pkg-config --cflags liblinediff) \
    "$(dirname "$0")/installed_consumer.cpp" \
    $(pkg-config --static --libs liblinediff) \
    -o "$out"
  "$out"
else
  # shellcheck disable=SC2046
  "$CXX" -std=c++17 -Wall -Wextra -Wpedantic -Werror \
    $(pkg-config --cflags liblinediff) \
    "$(dirname "$0")/installed_consumer.cpp" \
    $(pkg-config --libs liblinediff) \
    -o "$out"
  LD_LIBRARY_PATH=$sysroot/usr/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH} "$out"
fi

printf '%s\n' 'qualify-installed: ok'
