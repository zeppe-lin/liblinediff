liblinediff
===========

`liblinediff` is a C++17 library for comparing exact byte documents as ordered
logical lines and rendering timestamp-free unified differences.

It currently provides:

* byte-preserving line documents;
* explicit input, line-count, and trace-memory limits;
* shortest insertion/deletion scripts computed with Myers;
* canonical change regions;
* edit-script replay; and
* unified diff rendering with configurable labels and context.

Line identity includes exact bytes and final-newline state.  Carriage returns,
NUL bytes, invalid UTF-8, and every other byte are compared without decoding or
normalization.

Unified output escapes control bytes in labels, retains document bytes, and
emits the conventional marker for unterminated lines.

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
