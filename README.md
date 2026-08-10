liblinediff
===========

`liblinediff` is a C++17 library for comparing exact byte documents as ordered
logical lines.

It provides:

* byte-preserving line documents;
* explicit input, line-count, and trace-memory limits;
* shortest insertion/deletion scripts computed with Myers;
* canonical change regions;
* edit-script replay;
* semantically classified unified-diff record streaming;
* timestamp-free plain unified diff rendering; and
* literal two-way conflict rendering.

Line identity includes exact bytes and final-newline state.  Carriage returns,
NUL bytes, invalid UTF-8, and every other byte are compared without decoding or
normalization.

`liblinediff` compares and renders ordered line state.  It does not classify
files as text or binary, inspect package data, choose a conflict winner, apply a
patch, mutate a filesystem, or execute presentation tools.

Model
-----

The public flow is:

```text
bytes or regular files
          |
          v
       document
          |
          v
       compare
          |
          v
      comparison
       |       |
       |       +-- changes and edit replay
       |
       +---------- semantic unified records or conflict rendering
```

A comparison owns both input documents.  Its operations and changed regions
therefore remain bound to the exact bytes that were compared.

Unified rendering assigns a semantic kind to every old header, new header,
hunk header, context line, deletion, insertion, and missing-newline marker
before passing the serialized record to a consumer.  The library emits no
terminal escape sequences.  A terminal, HTML, or structured-output frontend
may style records without parsing their leading bytes.

`render_unified()` is the plain-byte convenience interface over the same
semantic record stream.  A requested context larger than the remaining edit
stream saturates at the available document bounds; context arithmetic never
wraps.

Conflict rendering represents every changed region with both sides, including
an empty side for a pure insertion or deletion.  It does not select a winner or
claim three-way merge semantics.

Requirements
------------

Build-time requirements:

* a C++17 compiler;
* Meson 1.6.0 or later;
* Ninja; and
* pkg-config.

`patch(1)` is used only by the optional interoperability tests.  `scdoc(1)` is
optional and is only needed to build the manual page.  Doxygen is optional and
is only needed to build the generated API reference.

Building
--------

Shared library:

```sh
meson setup build
meson compile -C build
meson test -C build --print-errorlogs
```

Static library:

```sh
meson setup build-static \
  -Ddefault_library=static \
  -Dlink_mode=static
meson compile -C build-static
meson test -C build-static --print-errorlogs
```

Installation:

```sh
meson install -C build
```

The project intentionally rejects `default_library=both`.  Shared and static
artifacts are separate builds.

Tests may be disabled with:

```sh
meson setup build -Dtests=disabled
```

Interoperability tests may be required or disabled explicitly:

```sh
meson setup build -Dinterop_tests=enabled
meson setup build -Dinterop_tests=disabled
```

API documentation
-----------------

Public interfaces are documented with Doxygen comments under
`include/liblinediff`.

Generate the HTML reference from the project root with:

```sh
doxygen Doxyfile
```

The output is written to `build/docs/html`.

Using the library
-----------------

```cpp
#include <liblinediff/liblinediff.h>

const auto result = linediff::compare(
    "name=old\nmode=local\n",
    "name=new\nmode=local\n");

linediff::unified_options options;
options.old_label = "installed";
options.new_label = "incoming";

class terminal_sink final : public linediff::unified_sink {
public:
  void write(linediff::unified_record_kind kind,
             std::string_view bytes) override
  {
    // Select presentation from kind, then write bytes exactly.
  }
};

terminal_sink sink;
linediff::write_unified(result, sink, options);

const std::string plain_difference =
    linediff::render_unified(result, options);
```

Compiler and linker flags are available through pkg-config:

```sh
pkg-config --cflags --libs liblinediff
pkg-config --static --libs liblinediff
```

Testing
-------

The suite includes exact behavior tests, 40,401 exhaustive small document
pairs, 20,000 randomized comparisons checked against an independent LCS
oracle, 5,000 randomized semantic-record streams, resource-bound tests,
independent public-header builds, and 1,000 randomized unified diffs applied
by `patch(1)`.

See `TESTING.md` for the complete test contract.

Layout
------

* `include/liblinediff/` — public API;
* `src/` — library implementation;
* `tests/unit/` — model, algorithm, limits, and renderer examples;
* `tests/mechanism/` — concrete regular-file ingestion;
* `tests/property/` — exhaustive and randomized independent oracles;
* `tests/integration/` — external `patch(1)` interoperability;
* `tests/header/` — independent installed-header compilation;
* `tests/contracts/` — ABI, metadata, documentation, CI, and layout contracts;
* `man/` — manual source; and
* `.github/workflows/` — shared/static, sanitizer, installed, and docs CI.

License
-------

`liblinediff` is licensed under the GNU General Public License version 3 or
later.  See `COPYING` for the license terms and `COPYRIGHT` for notices.
