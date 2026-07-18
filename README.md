liblinediff
===========

`liblinediff` is a C++17 library for comparing exact byte documents as ordered
logical lines.

It currently provides:

* byte-preserving line documents;
* explicit input, line-count, and trace-memory limits;
* shortest insertion/deletion scripts computed with Myers;
* canonical change regions;
* edit-script replay;
* timestamp-free unified diff rendering; and
* literal two-way conflict rendering.

Line identity includes exact bytes and final-newline state.  Carriage returns,
NUL bytes, invalid UTF-8, and every other byte are compared without decoding or
normalization.

Conflict rendering represents every changed region with both sides, including
an empty side for a pure insertion or deletion.  It does not select a winner or
claim three-way merge semantics.

The test suite checks exact model and renderer behavior, parsing and trace
limits, every small document pair over a fixed line alphabet, 20,000 randomized
comparisons against an independent LCS oracle, public-header self-containment,
and 1,000 generated unified diffs applied by `patch(1)`.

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

Tests may be disabled with `-Dtests=disabled`.  Interoperability tests may be
required or disabled explicitly with `-Dinterop_tests=enabled` or
`-Dinterop_tests=disabled`.

License
-------

`liblinediff` is licensed under the GNU General Public License version 3 or
later.  See `COPYING` for the license terms and `COPYRIGHT` for notices.
