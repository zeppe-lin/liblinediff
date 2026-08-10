// SPDX-FileCopyrightText: 2026 Alexandr Savca
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef LIBLINEDIFF_DOCUMENT_H
#define LIBLINEDIFF_DOCUMENT_H

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include <liblinediff/visibility.h>

namespace linediff {

namespace detail {
struct document_access;
}

/** Resource limits applied while parsing and comparing documents. */
struct limits {
  /** Maximum size of either input document in bytes. */
  std::size_t max_input_bytes{64U * 1024U * 1024U};

  /** Maximum number of logical lines in either input document. */
  std::size_t max_lines{1'000'000U};

  /** Maximum memory used by the Myers backtracking trace. */
  std::size_t max_trace_bytes{256U * 1024U * 1024U};
};

/** A non-owning view of one logical line. */
struct line_view {
  /** Exact line bytes, excluding the terminating newline byte. */
  std::string_view bytes;

  /** Whether the line ended with a newline byte in the source document. */
  bool terminated{false};
};

/**
 * An immutable byte document indexed as logical lines.
 *
 * A newline byte terminates a line but is not included in line_view::bytes.
 * Carriage returns, NUL bytes, invalid UTF-8, and all other bytes are retained
 * without normalization.
 */
class document {
public:
  /** Construct an empty document. */
  document() = default;

  /**
   * Parse exact bytes into a line-indexed document.
   *
   * @param bytes Bytes to own and index.
   * @param resource_limits Limits applied during parsing.
   * @return Parsed document.
   * @throws limit_error if the byte or line limit is exceeded.
   */
  static LINEDIFF_API document parse(std::string bytes,
                        const limits& resource_limits = {});

  /**
   * Read and parse a regular file without text decoding.
   *
   * @param path File to read.
   * @param resource_limits Limits applied before and during reading.
   * @return Parsed file contents.
   * @throws std::system_error if file metadata cannot be read.
   * @throws error if the file contents cannot be read.
   * @throws limit_error if a configured limit is exceeded.
   */
  static LINEDIFF_API document read_file(const std::filesystem::path& path,
                            const limits& resource_limits = {});

  /** Return the exact owned input bytes. */
  LINEDIFF_API const std::string& bytes() const noexcept;

  /** Return the number of logical lines. */
  LINEDIFF_API std::size_t line_count() const noexcept;

  /**
   * Return one logical line.
   *
   * @param index Zero-based line index.
   * @throws std::out_of_range if @p index is not valid.
   */
  LINEDIFF_API line_view line(std::size_t index) const;

private:
  struct line_index {
    std::size_t begin{0};
    std::size_t size{0};
    bool terminated{false};
    std::uint64_t hash{0};
  };

  std::string bytes_;
  std::vector<line_index> lines_;

  friend struct detail::document_access;
};

} // namespace linediff

#endif
