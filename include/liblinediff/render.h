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

} // namespace linediff

#endif
