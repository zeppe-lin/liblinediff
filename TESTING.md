liblinediff testing
===================

The test suite is part of the public contract.  It is organized so one faulty
implementation path cannot certify itself.

Model tests
-----------

`unit/document_test.cpp` contains 12 named cases covering:

* empty, terminated, and unterminated documents;
* empty logical lines and final-newline behavior;
* CR, NUL, and invalid UTF-8 preservation;
* bounds-checked access; and
* exact byte and line limits.

Concrete file mechanism
-----------------------

`mechanism/document_file_test.cpp` contains 3 named cases for byte-exact
regular-file ingestion, pre-read byte-limit refusal, and missing-path errors.

Algorithm examples
------------------

`unit/algorithm_test.cpp` contains 14 named edit-script cases.  It verifies empty
sides, replacements, prefix/suffix trimming, line-termination identity,
repeated-line determinism, cursor normalization, change grouping, replay, and
trace rejection.

Exhaustive oracle
-----------------

`property/exhaustive_test.cpp` constructs 201 distinct documents containing
up to four lines over the alphabet `{"", "a", "b"}`, with both terminated and
unterminated final-line states where representable.

All 40,401 ordered document pairs are compared.  Each result is checked against
an independent dynamic-programming longest-common-subsequence oracle and then
replayed to the exact new bytes.

Randomized oracle
-----------------

`property/property_test.cpp` generates 20,000 deterministic document pairs
with varying line counts, lengths, termination states, repeated values, and embedded NUL
bytes.

For every pair it verifies:

* shortest distance against an independent LCS oracle;
* cursor progression and equal-line identity;
* erase-before-insert canonicalization;
* change summaries against the underlying operations;
* exact replay to the new bytes; and
* deterministic output from a repeated comparison.

Renderer tests
--------------

`unit/unified_test.cpp` contains 15 exact-output cases for hunk ranges, empty
sides, context sizes, separated and merged hunks, unterminated lines, escaped labels,
CR bytes, NUL bytes, and large replacement regions.

`unit/unified_record_test.cpp` contains 8 named cases for semantic record
ordering, misleading source prefixes, separate missing-newline markers, byte-exact plain
serialization, NUL preservation, and sink exception propagation.

`property/unified_record_property_test.cpp` generates 5,000 deterministic
document pairs containing repeated lines, diff-like source prefixes, carriage returns, NUL
bytes, and varied final-newline states.  It verifies semantic stream structure,
changed-line identity against the edit script, complete records, and byte-exact
agreement with the plain renderer.

`unit/conflict_test.cpp` contains 9 exact-output cases for replacements, pure
insertions, pure deletions, multiple regions, unterminated lines, escaped
labels, and NUL bytes.

Independent interoperability
----------------------------

`integration/unified_patch_test.py` invokes a separately built public-API
client and applies the resulting unified output with `patch(1)`.  Ten fixed cases and 1,000
randomized pairs must reproduce the new document byte for byte.

This test is enabled automatically when `patch(1)` is found.  CI requires it
with `-Dinterop_tests=enabled`.

Limits and API surface
----------------------

`unit/limits_test.cpp` exercises exact parse boundaries, zero-trace fast paths,
frontier rejection, exact live-frontier-plus-snapshot budgeting, trace-growth
rejection, and large common-region trimming.

Every installed header is compiled as the only project header in an independent
translation unit.  This prevents accidental public dependence on include order
or unrelated transitive headers.  Shared builds additionally compare the exact
dynamic symbol set with `abi/liblinediff.exports`.

Validation builds
-----------------

Release validation uses:

* GCC shared and static builds with `-Dwerror=true`;
* Clang shared and static builds with `-Dwerror=true`;
* AddressSanitizer and UndefinedBehaviorSanitizer; and
* an installed pkg-config client built outside the source tree.

The installed-consumer claim is executable: CI installs through `DESTDIR` and
runs `ci/qualify-installed.sh` against the staged headers, pkg-config metadata,
and shared or static library rather than the build-tree dependency object.
