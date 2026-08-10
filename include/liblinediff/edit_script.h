// SPDX-FileCopyrightText: 2026 Alexandr Savca
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef LIBLINEDIFF_EDIT_SCRIPT_H
#define LIBLINEDIFF_EDIT_SCRIPT_H

#include <cstddef>
#include <string>
#include <vector>

#include <liblinediff/document.h>
#include <liblinediff/visibility.h>

namespace linediff {

/** Kind of one operation in a shortest line edit script. */
enum class edit_kind {
  /** Consume an equal line from both documents. */
  equal,

  /** Consume one line from the old document. */
  erase,

  /** Consume one line from the new document. */
  insert,
};

/** One line operation in an edit script. */
struct edit {
  /** Operation kind. */
  edit_kind kind{edit_kind::equal};

  /** Old-document cursor before this operation. */
  std::size_t old_index{0};

  /** New-document cursor before this operation. */
  std::size_t new_index{0};
};

/** One maximal non-equal region in a comparison. */
struct change {
  /** First old-document line in the changed region. */
  std::size_t old_begin{0};

  /** Number of old-document lines in the changed region. */
  std::size_t old_count{0};

  /** First new-document line in the changed region. */
  std::size_t new_begin{0};

  /** Number of new-document lines in the changed region. */
  std::size_t new_count{0};
};

/** An owned pair of documents and their shortest line edit script. */
class comparison {
public:
  /** Return the old document. */
  LINEDIFF_API const document& old_document() const noexcept;

  /** Return the new document. */
  LINEDIFF_API const document& new_document() const noexcept;

  /** Return canonical line operations. */
  LINEDIFF_API const std::vector<edit>& edits() const noexcept;

  /** Return maximal changed regions. */
  LINEDIFF_API const std::vector<change>& changes() const noexcept;

  /** Return the number of erase and insert operations. */
  LINEDIFF_API std::size_t edit_distance() const noexcept;

  /** Return true when both documents have identical line sequences. */
  LINEDIFF_API bool identical() const noexcept;

private:
  comparison(document old_document, document new_document,
             std::vector<edit> edits, std::vector<change> changes,
             std::size_t edit_distance);

  document old_document_;
  document new_document_;
  std::vector<edit> edits_;
  std::vector<change> changes_;
  std::size_t edit_distance_{0};

  friend comparison compare(document, document, const limits&);
};

/**
 * Apply a comparison's edit script to its old document.
 *
 * @param value Comparison to replay.
 * @return Bytes reconstructed from equal old lines and inserted new lines.
 */
LINEDIFF_API std::string apply(const comparison& value);

} // namespace linediff

#endif
