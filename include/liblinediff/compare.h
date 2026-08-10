// SPDX-FileCopyrightText: 2026 Alexandr Savca
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef LIBLINEDIFF_COMPARE_H
#define LIBLINEDIFF_COMPARE_H

#include <string>

#include <liblinediff/document.h>
#include <liblinediff/edit_script.h>
#include <liblinediff/visibility.h>

namespace linediff {

/**
 * Compute a shortest insertion/deletion script with the Myers algorithm.
 *
 * Common prefixes and suffixes are removed before the frontier is built.
 * Non-equal regions are canonicalized so erasures precede insertions.
 *
 * @param old_document Old document, moved into the returned comparison.
 * @param new_document New document, moved into the returned comparison.
 * @param resource_limits Trace-memory limit.
 * @return Owned comparison and shortest edit script.
 * @throws limit_error if the frontier or trace exceeds configured limits.
 */
LINEDIFF_API comparison compare(document old_document, document new_document,
                   const limits& resource_limits = {});

/**
 * Parse and compare two exact byte strings.
 *
 * @param old_bytes Old document bytes.
 * @param new_bytes New document bytes.
 * @param resource_limits Parsing and comparison limits.
 * @return Owned comparison and shortest edit script.
 */
LINEDIFF_API comparison compare(std::string old_bytes, std::string new_bytes,
                   const limits& resource_limits = {});

} // namespace linediff

#endif
