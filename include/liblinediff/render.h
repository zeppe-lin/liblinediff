// SPDX-FileCopyrightText: 2026 Alexandr Savca
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef LIBLINEDIFF_RENDER_H
#define LIBLINEDIFF_RENDER_H

#include <cstddef>
#include <string>

#include <liblinediff/edit_script.h>

namespace linediff {

/** Options controlling timestamp-free unified diff rendering. */
struct unified_options {
  /** Label written after the `---` header prefix. */
  std::string old_label{"old"};

  /** Label written after the `+++` header prefix. */
  std::string new_label{"new"};

  /** Number of unchanged lines retained around each hunk. */
  std::size_t context{3U};
};

/**
 * Render a comparison as a timestamp-free unified diff.
 *
 * Labels escape control bytes and backslashes. Document bytes are otherwise
 * emitted exactly. Unterminated lines receive the conventional diagnostic
 * marker on the following output line.
 *
 * @param value Comparison to render.
 * @param options Header labels and context size.
 * @return Empty string for identical inputs, otherwise unified diff bytes.
 */
std::string render_unified(const comparison& value,
                           const unified_options& options = {});

/** Options controlling literal two-way conflict rendering. */
struct conflict_options {
  /** Label written after the old-side marker. */
  std::string old_label{"old"};

  /** Label written after the new-side marker. */
  std::string new_label{"new"};
};

/** Result of rendering literal two-way conflict blocks. */
struct conflict_result {
  /** Complete rendered bytes. */
  std::string text;

  /** Number of changed regions represented by conflict markers. */
  std::size_t conflicts{0};
};

/**
 * Render every changed region as a literal two-way conflict block.
 *
 * Insertions and deletions retain an empty opposite side. The function does
 * not choose a winner and does not claim three-way merge semantics.
 *
 * @param value Comparison to render.
 * @param options Marker labels.
 * @return Conflict-marked bytes and the number of marked regions.
 */
conflict_result render_conflicts(const comparison& value,
                                 const conflict_options& options = {});

} // namespace linediff

#endif
