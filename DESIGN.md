liblinediff design
==================

Purpose
-------

`liblinediff` compares two exact byte documents as ordered logical lines.  It
owns document indexing, shortest edit-script generation, changed-region
summaries, script replay, and deterministic rendering.

It does not inspect package archives, traverse package state, decide whether a
file is textual, select a conflict winner, execute an editor or pager, or apply
filesystem mutations.  Those decisions belong to consumers.

Document model
--------------

A document owns one byte string and a line index into that string.  A newline
byte terminates a line but is not included in the corresponding line view.
There is no synthetic empty line after a final newline.

Line identity consists of:

* the exact bytes before the terminating newline; and
* whether the line was terminated.

The index stores a 64-bit FNV-1a value as a rejection filter.  Hash equality is
never accepted as line equality; the bytes and termination state are compared
as well.

The parser treats all bytes as data.  In particular, NUL bytes do not cause a
binary classification.  A consumer may impose such policy before calling the
library.

Comparison model
----------------

The comparison result owns both documents, the edit script, changed-region
summaries, and the insertion/deletion distance.

The script contains one operation per consumed line:

* `equal` consumes one line from each document;
* `erase` consumes one old line; and
* `insert` consumes one new line.

Every operation records both cursors before it executes.  After Myers
backtracking, each non-equal region is canonicalized so all erasures precede
all insertions.  This does not change edit distance; it makes output and
consumer iteration deterministic.

A `change` is one maximal non-equal region.  It contains old and new line
ranges and does not prescribe a resolution.

Algorithm and bounds
--------------------

The implementation removes equal prefixes and suffixes before constructing a
Myers frontier over the remaining middle region.  It retains frontier snapshots
for backtracking.

The caller controls three independent limits:

* bytes per input document;
* lines per input document; and
* bytes retained for the frontier and backtracking trace.

Every multiplication and width calculation used for trace allocation is
checked before allocation.  The trace budget covers the live Myers frontier
and retained backtracking snapshot element storage together; the final frontier
is not retained as an unused snapshot.  Identical inputs and pure
insertion/deletion cases avoid the frontier and therefore remain valid with a
zero trace limit.

Rendering
---------

Unified rendering is timestamp-free.  Labels escape control bytes and
backslashes; document bytes are otherwise emitted exactly.  Unterminated lines
receive the conventional `No newline at end of file` marker.  Context expansion
saturates at the available edit-stream bounds, including when the caller passes
the maximum representable `std::size_t`; index arithmetic is never allowed to
wrap.

Before output reaches a consumer, every serialized unified-diff record is
classified as an old header, new header, hunk header, context line, deletion,
insertion, or missing-newline marker.  `write_unified()` streams those records
to a `unified_sink`; `render_unified()` uses the same path to concatenate plain
bytes.

Classification is part of comparison presentation semantics.  Styling is not.
The library emits no ANSI escapes, chooses no color policy, and does not inspect
terminals.  Consumers can style records without reparsing diff prefixes.

Each sink call receives one complete record including its terminating newline.
The view is valid only during the call.  A sink exception propagates immediately
and no rollback is attempted.

Conflict rendering is deliberately literal.  Every changed region receives
old and new marker sections, including empty sections for pure insertions and
deletions.  It is not a merge algorithm.

Object lifetime and concurrency
-------------------------------

A comparison owns the documents referenced by its operations.  Accessors
return immutable references and views.  They remain valid until the owning
object is destroyed or moved.

The implementation has no global mutable state.  Independent objects and
shared immutable objects may be read concurrently.

Error model
-----------

Library-specific failures derive from `linediff::error`.  Resource-limit
violations use `linediff::limit_error`.  Standard allocation, filesystem, and
bounds exceptions are not translated.
