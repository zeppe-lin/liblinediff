// SPDX-FileCopyrightText: 2026 Alexandr Savca <alexandr.savca89@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <liblinediff/render.h>

#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace linediff {

unified_sink::~unified_sink() = default;

namespace {

bool consumes_old(edit_kind kind) noexcept
{
  return kind != edit_kind::insert;
}

bool consumes_new(edit_kind kind) noexcept
{
  return kind != edit_kind::erase;
}

void emit_record(
    unified_sink& sink,
    unified_record_kind kind,
    std::string bytes)
{
  sink.write(kind, bytes);
}

void emit_prefixed_line(
    unified_sink& sink,
    unified_record_kind kind,
    char prefix,
    const document& value,
    std::size_t index)
{
  const line_view line = value.line(index);
  std::string record;

  record.reserve(line.bytes.size() + 2U);
  record.push_back(prefix);
  record.append(line.bytes.data(), line.bytes.size());
  record.push_back('\n');
  emit_record(sink, kind, std::move(record));

  if (!line.terminated) {
    emit_record(
        sink,
        unified_record_kind::no_newline,
        "\\ No newline at end of file\n");
  }
}

std::string escape_label(const std::string& value)
{
  std::string output;
  output.reserve(value.size());
  for (const unsigned char byte : value) {
    switch (byte) {
    case '\\':
      output.append("\\\\");
      break;
    case '\n':
      output.append("\\n");
      break;
    case '\r':
      output.append("\\r");
      break;
    case '\t':
      output.append("\\t");
      break;
    default:
      if (byte < 0x20U || byte == 0x7fU) {
        static constexpr char hex[] = "0123456789abcdef";
        output.append("\\x");
        output.push_back(hex[(byte >> 4U) & 0x0fU]);
        output.push_back(hex[byte & 0x0fU]);
      } else {
        output.push_back(static_cast<char>(byte));
      }
      break;
    }
  }
  return output;
}

std::string range_text(std::size_t before, std::size_t count)
{
  const std::size_t start = count == 0U ? before : before + 1U;
  if (count == 1U) {
    return std::to_string(start);
  }
  return std::to_string(start) + ',' + std::to_string(count);
}

std::vector<std::pair<std::size_t, std::size_t>> collect_hunks(
    const std::vector<edit>& edits,
    std::size_t context)
{
  std::vector<std::pair<std::size_t, std::size_t>> hunks;
  for (std::size_t index = 0; index < edits.size(); ++index) {
    if (edits[index].kind == edit_kind::equal) {
      continue;
    }

    const std::size_t begin = index > context ? index - context : 0U;
    const std::size_t remaining = edits.size() - index - 1U;
    const std::size_t end = context >= remaining
        ? edits.size()
        : index + context + 1U;
    if (hunks.empty() || begin > hunks.back().second) {
      hunks.emplace_back(begin, end);
    } else {
      hunks.back().second = std::max(hunks.back().second, end);
    }
  }
  return hunks;
}

void append_line_bytes(
    std::string& output,
    const document& value,
    std::size_t index)
{
  const line_view line = value.line(index);
  output.append(line.bytes.data(), line.bytes.size());
  if (line.terminated) {
    output.push_back('\n');
  }
}

void append_marker(std::string& output, const std::string& marker)
{
  if (!output.empty() && output.back() != '\n') {
    output.push_back('\n');
  }
  output.append(marker);
  output.push_back('\n');
}

} // namespace

void write_unified(
    const comparison& value,
    unified_sink& sink,
    const unified_options& options)
{
  if (value.identical()) {
    return;
  }

  const std::vector<edit>& edits = value.edits();
  const auto hunks = collect_hunks(edits, options.context);

  std::vector<std::size_t> old_before(edits.size() + 1U, 0U);
  std::vector<std::size_t> new_before(edits.size() + 1U, 0U);
  for (std::size_t index = 0; index < edits.size(); ++index) {
    old_before[index + 1U] = old_before[index] +
        (consumes_old(edits[index].kind) ? 1U : 0U);
    new_before[index + 1U] = new_before[index] +
        (consumes_new(edits[index].kind) ? 1U : 0U);
  }

  emit_record(
    sink,
    unified_record_kind::old_header,
    "--- " + escape_label(options.old_label) + "\n");

  emit_record(
    sink,
    unified_record_kind::new_header,
    "+++ " + escape_label(options.new_label) + "\n");

  for (const auto& hunk : hunks) {
    const std::size_t begin = hunk.first;
    const std::size_t end = hunk.second;
    const std::size_t old_count = old_before[end] - old_before[begin];
    const std::size_t new_count = new_before[end] - new_before[begin];

    std::string header{"@@ -"};
    header.append(range_text(old_before[begin], old_count));
    header.append(" +");
    header.append(range_text(new_before[begin], new_count));
    header.append(" @@\n");

    emit_record(
        sink,
        unified_record_kind::hunk_header,
        std::move(header));

    for (std::size_t index = begin; index < end; ++index) {
      const edit& item = edits[index];
      switch (item.kind) {
      case edit_kind::equal:
        emit_prefixed_line(
            sink,
            unified_record_kind::context,
            ' ',
            value.old_document(),
            item.old_index);
        break;
      case edit_kind::erase:
        emit_prefixed_line(
            sink,
            unified_record_kind::deletion,
            '-',
            value.old_document(),
            item.old_index);
        break;
      case edit_kind::insert:
        emit_prefixed_line(
            sink,
            unified_record_kind::insertion,
            '+',
            value.new_document(),
            item.new_index);
        break;
      }
    }
  }
}

namespace {

class string_unified_sink final : public unified_sink {
public:
  void write(unified_record_kind, std::string_view bytes) override
  {
    output_.append(bytes.data(), bytes.size());
  }

  std::string take()
  {
    return std::move(output_);
  }

private:
  std::string output_;
};

} // namespace

std::string render_unified(
    const comparison& value,
    const unified_options& options)
{
  string_unified_sink sink;
  write_unified(value, sink, options);
  return sink.take();
}


conflict_result render_conflicts(
    const comparison& value,
    const conflict_options& options)
{
  conflict_result result;
  std::size_t position = 0;
  while (position < value.edits().size()) {
    if (value.edits()[position].kind == edit_kind::equal) {
      append_line_bytes(
          result.text,
          value.old_document(),
          value.edits()[position].old_index);
      ++position;
      continue;
    }

    const std::size_t begin = position;
    while (position < value.edits().size() &&
           value.edits()[position].kind != edit_kind::equal) {
      ++position;
    }

    append_marker(result.text, "<<<<<<< " + escape_label(options.old_label));
    for (std::size_t index = begin; index < position; ++index) {
      if (value.edits()[index].kind == edit_kind::erase) {
        append_line_bytes(
            result.text,
            value.old_document(),
            value.edits()[index].old_index);
      }
    }
    append_marker(result.text, "=======");
    for (std::size_t index = begin; index < position; ++index) {
      if (value.edits()[index].kind == edit_kind::insert) {
        append_line_bytes(
            result.text,
            value.new_document(),
            value.edits()[index].new_index);
      }
    }
    append_marker(result.text, ">>>>>>> " + escape_label(options.new_label));
    ++result.conflicts;
  }

  return result;
}

} // namespace linediff
