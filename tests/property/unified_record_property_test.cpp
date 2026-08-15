// SPDX-FileCopyrightText: 2026 Alexandr Savca <alexandr.savca89@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "test_support.h"

#include <liblinediff/compare.h>
#include <liblinediff/render.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <random>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

struct source_line {
  std::string bytes;
  bool terminated{false};
};

struct emitted_record {
  linediff::unified_record_kind kind;
  std::string bytes;
};

class recording_sink final : public linediff::unified_sink {
public:
  void write(linediff::unified_record_kind kind,
             std::string_view bytes) override
  {
    records.push_back(emitted_record{kind, std::string(bytes)});
  }

  std::vector<emitted_record> records;
};

std::string encode(const std::vector<source_line>& lines)
{
  std::string output;
  for (const source_line& line : lines) {
    output.append(line.bytes);
    if (line.terminated)
      output.push_back('\n');
  }
  return output;
}

std::vector<source_line> generate(std::mt19937_64& random)
{
  static const std::vector<std::string> tokens = {
      "", "a", "b", "+value", "-value", "--- label", "+++ label",
      "@@ range", std::string("nul\0byte", 8), "carriage\r",
  };

  std::uniform_int_distribution<std::size_t> count_distribution(0U, 16U);
  std::uniform_int_distribution<std::size_t> token_distribution(
      0U, tokens.size() - 1U);
  std::bernoulli_distribution termination_distribution(0.8);

  const std::size_t count = count_distribution(random);
  std::vector<source_line> result;
  result.reserve(count);
  for (std::size_t index = 0; index < count; ++index) {
    source_line line;
    line.bytes = tokens[token_distribution(random)];
    line.terminated =
        index + 1U < count || termination_distribution(random);
    result.push_back(std::move(line));
  }
  return result;
}

std::string serialized_line(char prefix, linediff::line_view line)
{
  std::string output;
  output.reserve(line.bytes.size() + 2U);
  output.push_back(prefix);
  output.append(line.bytes.data(), line.bytes.size());
  output.push_back('\n');
  return output;
}

std::string join(const std::vector<emitted_record>& records)
{
  std::string output;
  for (const emitted_record& record : records)
    output.append(record.bytes);
  return output;
}

void verify_changed_lines(const linediff::comparison& value,
                          const std::vector<emitted_record>& records)
{
  std::vector<linediff::line_view> erased;
  std::vector<linediff::line_view> inserted;
  for (const linediff::edit& edit : value.edits()) {
    if (edit.kind == linediff::edit_kind::erase)
      erased.push_back(value.old_document().line(edit.old_index));
    if (edit.kind == linediff::edit_kind::insert)
      inserted.push_back(value.new_document().line(edit.new_index));
  }

  std::size_t erase_index = 0U;
  std::size_t insert_index = 0U;
  linediff::unified_record_kind previous =
      linediff::unified_record_kind::old_header;
  for (const emitted_record& record : records) {
    TEST_CHECK(!record.bytes.empty());
    TEST_CHECK_EQ(record.bytes.back(), '\n');

    switch (record.kind) {
    case linediff::unified_record_kind::old_header:
      TEST_CHECK(record.bytes.rfind("--- ", 0U) == 0U);
      break;
    case linediff::unified_record_kind::new_header:
      TEST_CHECK(record.bytes.rfind("+++ ", 0U) == 0U);
      break;
    case linediff::unified_record_kind::hunk_header:
      TEST_CHECK(record.bytes.rfind("@@ -", 0U) == 0U);
      break;
    case linediff::unified_record_kind::context:
      TEST_CHECK_EQ(record.bytes.front(), ' ');
      break;
    case linediff::unified_record_kind::deletion:
      TEST_CHECK(erase_index < erased.size());
      TEST_CHECK_EQ(record.bytes, serialized_line('-', erased[erase_index]));
      ++erase_index;
      break;
    case linediff::unified_record_kind::insertion:
      TEST_CHECK(insert_index < inserted.size());
      TEST_CHECK_EQ(record.bytes,
                    serialized_line('+', inserted[insert_index]));
      ++insert_index;
      break;
    case linediff::unified_record_kind::no_newline:
      TEST_CHECK(previous == linediff::unified_record_kind::context ||
                 previous == linediff::unified_record_kind::deletion ||
                 previous == linediff::unified_record_kind::insertion);
      TEST_CHECK_EQ(record.bytes,
                    std::string("\\ No newline at end of file\n"));
      break;
    }
    previous = record.kind;
  }

  TEST_CHECK_EQ(erase_index, erased.size());
  TEST_CHECK_EQ(insert_index, inserted.size());
}

} // namespace

int main()
{
  test_support::suite tests;

  tests.run("5000 semantic streams preserve changed-line identity", [] {
    std::mt19937_64 random(UINT64_C(0x4c494e4544494646));
    std::uniform_int_distribution<std::size_t> context_distribution(0U, 5U);

    for (std::size_t iteration = 0; iteration < 5000U; ++iteration) {
      const std::string old_bytes = encode(generate(random));
      const std::string new_bytes = encode(generate(random));
      const auto value = linediff::compare(old_bytes, new_bytes);

      linediff::unified_options options;
      options.old_label = "old\\name\n";
      options.new_label = std::string("new\t\x01", 5);
      options.context = context_distribution(random);

      recording_sink sink;
      linediff::write_unified(value, sink, options);

      if (value.identical()) {
        TEST_CHECK(sink.records.empty());
        continue;
      }

      TEST_CHECK(sink.records.size() >= 3U);
      TEST_CHECK_EQ(sink.records[0].kind,
                    linediff::unified_record_kind::old_header);
      TEST_CHECK_EQ(sink.records[1].kind,
                    linediff::unified_record_kind::new_header);
      TEST_CHECK_EQ(sink.records[2].kind,
                    linediff::unified_record_kind::hunk_header);
      TEST_CHECK_EQ(join(sink.records),
                    linediff::render_unified(value, options));
      verify_changed_lines(value, sink.records);
    }
  });

  return tests.finish();
}
