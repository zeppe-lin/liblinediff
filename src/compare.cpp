// SPDX-FileCopyrightText: 2026 Alexandr Savca
// SPDX-License-Identifier: GPL-3.0-or-later

#include <liblinediff/compare.h>
#include <liblinediff/error.h>

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

namespace linediff {

namespace detail {

struct document_access {
  static bool same_line(const document& lhs, std::size_t lhs_index,
                        const document& rhs, std::size_t rhs_index) noexcept
  {
    if (lhs_index >= lhs.lines_.size() || rhs_index >= rhs.lines_.size())
      return false;

    const document::line_index& left = lhs.lines_[lhs_index];
    const document::line_index& right = rhs.lines_[rhs_index];
    return left.terminated == right.terminated &&
           left.hash == right.hash &&
           std::string_view(lhs.bytes_).substr(left.begin, left.size) ==
               std::string_view(rhs.bytes_).substr(right.begin, right.size);
  }
};

} // namespace detail

namespace {

using index_type = std::ptrdiff_t;

bool same_line(const document& lhs, std::size_t lhs_index,
               const document& rhs, std::size_t rhs_index) noexcept
{
  return detail::document_access::same_line(lhs, lhs_index, rhs, rhs_index);
}

bool checked_product_exceeds(std::size_t lhs, std::size_t rhs,
                             std::size_t limit) noexcept
{
  return rhs != 0U && lhs > limit / rhs;
}

bool consumes_old(edit_kind kind) noexcept
{
  return kind != edit_kind::insert;
}

bool consumes_new(edit_kind kind) noexcept
{
  return kind != edit_kind::erase;
}

void normalize_positions(std::vector<edit>& edits)
{
  std::size_t old_index = 0;
  std::size_t new_index = 0;
  for (edit& value : edits) {
    value.old_index = old_index;
    value.new_index = new_index;
    if (consumes_old(value.kind))
      ++old_index;
    if (consumes_new(value.kind))
      ++new_index;
  }
}

std::vector<edit> canonicalize(std::vector<edit> edits)
{
  std::vector<edit> output;
  output.reserve(edits.size());

  std::size_t position = 0;
  while (position < edits.size()) {
    if (edits[position].kind == edit_kind::equal) {
      output.push_back(edits[position]);
      ++position;
      continue;
    }

    const std::size_t begin = position;
    while (position < edits.size() &&
           edits[position].kind != edit_kind::equal)
      ++position;

    for (std::size_t index = begin; index < position; ++index) {
      if (edits[index].kind == edit_kind::erase)
        output.push_back(edits[index]);
    }
    for (std::size_t index = begin; index < position; ++index) {
      if (edits[index].kind == edit_kind::insert)
        output.push_back(edits[index]);
    }
  }

  normalize_positions(output);
  return output;
}

std::vector<edit> compare_middle(const document& old_document,
                                 const document& new_document,
                                 std::size_t old_begin,
                                 std::size_t old_count,
                                 std::size_t new_begin,
                                 std::size_t new_count,
                                 const limits& resource_limits)
{
  std::vector<edit> result;
  if (old_count == 0U) {
    result.reserve(new_count);
    for (std::size_t index = 0; index < new_count; ++index)
      result.push_back({edit_kind::insert, old_begin, new_begin + index});
    return result;
  }
  if (new_count == 0U) {
    result.reserve(old_count);
    for (std::size_t index = 0; index < old_count; ++index)
      result.push_back({edit_kind::erase, old_begin + index, new_begin});
    return result;
  }

  if (old_count > static_cast<std::size_t>(
                      std::numeric_limits<index_type>::max()) ||
      new_count > static_cast<std::size_t>(
                      std::numeric_limits<index_type>::max()) ||
      old_count > std::numeric_limits<std::size_t>::max() - new_count)
    throw limit_error("line diff input is too large");

  const std::size_t maximum = old_count + new_count;
  if (maximum > (std::numeric_limits<std::size_t>::max() - 3U) / 2U)
    throw limit_error("line diff frontier is too large");

  const std::size_t width = maximum * 2U + 3U;
  if (checked_product_exceeds(width, sizeof(index_type),
                              resource_limits.max_trace_bytes))
    throw limit_error("line diff frontier exceeds trace limit");

  const std::size_t frontier_bytes = width * sizeof(index_type);
  const index_type offset = static_cast<index_type>(maximum + 1U);
  std::vector<index_type> frontier(width, 0);
  frontier[static_cast<std::size_t>(offset + 1)] = 0;
  std::vector<std::vector<index_type>> trace;

  std::size_t final_distance = 0;
  bool found = false;
  for (std::size_t distance = 0; distance <= maximum; ++distance) {
    const index_type signed_distance = static_cast<index_type>(distance);
    for (index_type diagonal = -signed_distance;
         diagonal <= signed_distance; diagonal += 2) {
      const std::size_t diagonal_index =
          static_cast<std::size_t>(offset + diagonal);
      index_type x = 0;
      if (diagonal == -signed_distance ||
          (diagonal != signed_distance &&
           frontier[diagonal_index - 1U] <
               frontier[diagonal_index + 1U])) {
        x = frontier[diagonal_index + 1U];
      } else {
        x = frontier[diagonal_index - 1U] + 1;
      }
      index_type y = x - diagonal;

      while (x < static_cast<index_type>(old_count) &&
             y < static_cast<index_type>(new_count) &&
             same_line(old_document,
                       old_begin + static_cast<std::size_t>(x),
                       new_document,
                       new_begin + static_cast<std::size_t>(y))) {
        ++x;
        ++y;
      }
      frontier[diagonal_index] = x;

      if (x >= static_cast<index_type>(old_count) &&
          y >= static_cast<index_type>(new_count)) {
        final_distance = distance;
        found = true;
        break;
      }
    }

    if (found)
      break;

    if (checked_product_exceeds(trace.size() + 2U, frontier_bytes,
                                resource_limits.max_trace_bytes))
      throw limit_error("line diff trace exceeds memory limit");
    trace.push_back(frontier);
  }

  if (!found)
    throw error("line diff failed to find an edit path");

  index_type x = static_cast<index_type>(old_count);
  index_type y = static_cast<index_type>(new_count);
  std::vector<edit> reversed;
  reversed.reserve(old_count + new_count);

  for (std::size_t distance = final_distance; distance > 0U; --distance) {
    const std::vector<index_type>& previous = trace[distance - 1U];
    const index_type signed_distance = static_cast<index_type>(distance);
    const index_type diagonal = x - y;
    const std::size_t diagonal_index =
        static_cast<std::size_t>(offset + diagonal);

    index_type previous_diagonal = 0;
    if (diagonal == -signed_distance ||
        (diagonal != signed_distance &&
         previous[diagonal_index - 1U] <
             previous[diagonal_index + 1U])) {
      previous_diagonal = diagonal + 1;
    } else {
      previous_diagonal = diagonal - 1;
    }

    const index_type previous_x = previous[static_cast<std::size_t>(
        offset + previous_diagonal)];
    const index_type previous_y = previous_x - previous_diagonal;

    while (x > previous_x && y > previous_y) {
      --x;
      --y;
      reversed.push_back({
          edit_kind::equal,
          old_begin + static_cast<std::size_t>(x),
          new_begin + static_cast<std::size_t>(y),
      });
    }

    if (x == previous_x) {
      --y;
      reversed.push_back({
          edit_kind::insert,
          old_begin + static_cast<std::size_t>(x),
          new_begin + static_cast<std::size_t>(y),
      });
    } else {
      --x;
      reversed.push_back({
          edit_kind::erase,
          old_begin + static_cast<std::size_t>(x),
          new_begin + static_cast<std::size_t>(y),
      });
    }
  }

  while (x > 0 && y > 0) {
    --x;
    --y;
    reversed.push_back({
        edit_kind::equal,
        old_begin + static_cast<std::size_t>(x),
        new_begin + static_cast<std::size_t>(y),
    });
  }
  while (x > 0) {
    --x;
    reversed.push_back({edit_kind::erase,
                        old_begin + static_cast<std::size_t>(x),
                        new_begin});
  }
  while (y > 0) {
    --y;
    reversed.push_back({edit_kind::insert,
                        old_begin,
                        new_begin + static_cast<std::size_t>(y)});
  }

  std::reverse(reversed.begin(), reversed.end());
  return reversed;
}

std::vector<change> collect_changes(const std::vector<edit>& edits)
{
  std::vector<change> result;
  std::size_t position = 0;
  while (position < edits.size()) {
    if (edits[position].kind == edit_kind::equal) {
      ++position;
      continue;
    }

    change value;
    value.old_begin = edits[position].old_index;
    value.new_begin = edits[position].new_index;
    while (position < edits.size() &&
           edits[position].kind != edit_kind::equal) {
      if (edits[position].kind == edit_kind::erase)
        ++value.old_count;
      else
        ++value.new_count;
      ++position;
    }
    result.push_back(value);
  }
  return result;
}

void append_line(std::string& output, const document& value,
                 std::size_t index)
{
  const line_view line = value.line(index);
  output.append(line.bytes.data(), line.bytes.size());
  if (line.terminated)
    output.push_back('\n');
}

} // namespace

comparison::comparison(document old_document, document new_document,
                       std::vector<edit> edits,
                       std::vector<change> changes,
                       std::size_t edit_distance)
    : old_document_(std::move(old_document)),
      new_document_(std::move(new_document)),
      edits_(std::move(edits)),
      changes_(std::move(changes)),
      edit_distance_(edit_distance)
{
}

const document& comparison::old_document() const noexcept
{
  return old_document_;
}

const document& comparison::new_document() const noexcept
{
  return new_document_;
}

const std::vector<edit>& comparison::edits() const noexcept
{
  return edits_;
}

const std::vector<change>& comparison::changes() const noexcept
{
  return changes_;
}

std::size_t comparison::edit_distance() const noexcept
{
  return edit_distance_;
}

bool comparison::identical() const noexcept
{
  return edit_distance_ == 0U;
}

comparison compare(document old_document, document new_document,
                   const limits& resource_limits)
{
  std::size_t prefix = 0;
  while (prefix < old_document.line_count() &&
         prefix < new_document.line_count() &&
         same_line(old_document, prefix, new_document, prefix))
    ++prefix;

  std::size_t suffix = 0;
  while (suffix < old_document.line_count() - prefix &&
         suffix < new_document.line_count() - prefix &&
         same_line(old_document,
                   old_document.line_count() - suffix - 1U,
                   new_document,
                   new_document.line_count() - suffix - 1U))
    ++suffix;

  std::vector<edit> edits;
  edits.reserve(old_document.line_count() + new_document.line_count());
  for (std::size_t index = 0; index < prefix; ++index)
    edits.push_back({edit_kind::equal, index, index});

  const std::size_t old_middle =
      old_document.line_count() - prefix - suffix;
  const std::size_t new_middle =
      new_document.line_count() - prefix - suffix;
  std::vector<edit> middle = compare_middle(
      old_document, new_document, prefix, old_middle, prefix, new_middle,
      resource_limits);
  edits.insert(edits.end(), middle.begin(), middle.end());

  for (std::size_t index = 0; index < suffix; ++index) {
    edits.push_back({
        edit_kind::equal,
        old_document.line_count() - suffix + index,
        new_document.line_count() - suffix + index,
    });
  }

  edits = canonicalize(std::move(edits));
  std::size_t distance = 0;
  for (const edit& value : edits) {
    if (value.kind != edit_kind::equal)
      ++distance;
  }

  std::vector<change> changes = collect_changes(edits);
  return comparison(std::move(old_document), std::move(new_document),
                    std::move(edits), std::move(changes), distance);
}

comparison compare(std::string old_bytes, std::string new_bytes,
                   const limits& resource_limits)
{
  return compare(document::parse(std::move(old_bytes), resource_limits),
                 document::parse(std::move(new_bytes), resource_limits),
                 resource_limits);
}

std::string apply(const comparison& value)
{
  std::string output;
  output.reserve(value.new_document().bytes().size());
  for (const edit& item : value.edits()) {
    switch (item.kind) {
    case edit_kind::equal:
      append_line(output, value.old_document(), item.old_index);
      break;
    case edit_kind::erase:
      break;
    case edit_kind::insert:
      append_line(output, value.new_document(), item.new_index);
      break;
    }
  }
  return output;
}

} // namespace linediff
