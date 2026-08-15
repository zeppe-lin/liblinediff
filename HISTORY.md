# liblinediff history

## 0.2.2 (unreleased)

- Modernized headers, docs, and COPYRIGHT metadata.
- Refactored header tests to use a single template with Meson
  `configure_file()`.

## 0.2.1

- Saturate unified-diff context at document bounds instead of allowing `size_t`
  arithmetic to wrap.
- Keep the Myers frontier and retained backtracking snapshots within the
  configured trace-memory budget, without retaining an unused final snapshot.
- Freeze the intended shared-library symbol surface and qualify installed
  pkg-config consumers.
- Organize the test suite by semantic ownership, mechanism, properties,
  integration, public headers, support, and repository contracts.

## 0.2.0

Introduced semantically classified unified-diff record streaming while keeping
presentation policy outside the library.
