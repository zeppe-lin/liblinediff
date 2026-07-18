liblinediff
===========

`liblinediff` is a C++17 library for indexing exact byte documents as logical
lines.

The current implementation preserves line termination, carriage returns, NUL
bytes, invalid UTF-8, and every other input byte without normalization.  It
applies explicit byte and line-count limits while parsing strings or regular
files.

This first repository state establishes the document model used by the diff
engine introduced in the following commits.

Building
--------

```sh
meson setup build
meson compile -C build
meson test -C build --print-errorlogs
```

Static build:

```sh
meson setup build-static \
  -Ddefault_library=static \
  -Dlink_mode=static
meson compile -C build-static
meson test -C build-static --print-errorlogs
```

The project intentionally rejects `default_library=both`.  Shared and static
artifacts are separate builds.

License
-------

`liblinediff` is licensed under the GNU General Public License version 3 or
later.  See `COPYING` for the license terms and `COPYRIGHT` for notices.
