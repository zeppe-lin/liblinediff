// SPDX-FileCopyrightText: 2026 Alexandr Savca
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef LIBLINEDIFF_RENDER_H
#define LIBLINEDIFF_RENDER_H

#include <cstddef>
#include <string>
#include <string_view>

#include <liblinediff/edit_script.h>
#include <liblinediff/visibility.h>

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

/** Semantic role of one serialized unified-diff record. */
enum class unified_record_kind {
  /** Old-file header beginning with `---`. */
  old_header,

  /** New-file header beginning with `+++`. */
  new_header,

  /** Hunk range header beginning with `@@`. */
  hunk_header,

  /** Unchanged context line. */
  context,

  /** Line present only in the old document. */
  deletion,

  /** Line present only in the new document. */
  insertion,

  /** Conventional marker for an unterminated source line. */
  no_newline,
};

/**
 * Consumer of semantically classified unified-diff records.
 *
 * Each call receives one complete serialized record, including its terminating
 * newline byte. The view remains valid only for the duration of the call.
 * Implementations may write plain bytes, apply terminal styling, or translate
 * records into another presentation without parsing diff prefixes.
 */
class LINEDIFF_API unified_sink {
public:
  /** Destroy the sink. */
  virtual ~unified_sink();

  /**
   * Consume one unified-diff record.
   *
   * @param kind Semantic role assigned by the renderer.
   * @param bytes Complete serialized record including its final newline byte.
   */
  virtual void write(unified_record_kind kind,
                     std::string_view bytes) = 0;
};

/**
 * Stream a comparison as timestamp-free unified-diff records.
 *
 * Labels escape control bytes and backslashes. Document bytes are otherwise
 * emitted exactly. Unterminated lines produce a separate
 * unified_record_kind::no_newline record after the affected source line.
 * Identical inputs emit no records. Exceptions raised by @p sink propagate to
 * the caller; rendering has no rollback semantics.
 *
 * @param value Comparison to render.
 * @param sink Destination for semantically classified records.
 * @param options Header labels and context size.
 */
LINEDIFF_API void write_unified(const comparison& value, unified_sink& sink,
                   const unified_options& options = {});

/**
 * Render a comparison as a timestamp-free unified diff string.
 *
 * This is the plain-byte convenience interface over write_unified().
 *
 * @param value Comparison to render.
 * @param options Header labels and context size.
 * @return Empty string for identical inputs, otherwise unified diff bytes.
 */
LINEDIFF_API std::string render_unified(const comparison& value,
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
LINEDIFF_API conflict_result render_conflicts(const comparison& value,
                                 const conflict_options& options = {});

} // namespace linediff

#endif
