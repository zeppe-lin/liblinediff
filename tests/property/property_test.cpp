// SPDX-FileCopyrightText: 2026 Alexandr Savca <alexandr.savca89@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "test_support.h"

#include <liblinediff/compare.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <random>
#include <string>
#include <utility>
#include <vector>

namespace {

struct record {
  std::string bytes;
  bool terminated{false};
};

std::string encode(const std::vector<record>& records)
{
  std::string result;
  for (const record& value : records) {
    result += value.bytes;
    if (value.terminated) {
      result.push_back('\n');
    }
  }
  return result;
}

std::size_t oracle_distance(const linediff::document& old_document,
                            const linediff::document& new_document)
{
  std::vector<std::size_t> previous(new_document.line_count() + 1U, 0U);
  std::vector<std::size_t> current(new_document.line_count() + 1U, 0U);
  for (std::size_t old_index = 0; old_index < old_document.line_count();
       ++old_index) {
    for (std::size_t new_index = 0; new_index < new_document.line_count();
         ++new_index) {
      const auto old_line = old_document.line(old_index);
      const auto new_line = new_document.line(new_index);
      if (old_line.bytes == new_line.bytes &&
          old_line.terminated == new_line.terminated) {
        current[new_index + 1U] = previous[new_index] + 1U;
      } else {
        current[new_index + 1U] =
            std::max(previous[new_index + 1U], current[new_index]);
      }
    }
    std::swap(previous, current);
    std::fill(current.begin(), current.end(), 0U);
  }
  const std::size_t lcs = previous.back();
  return old_document.line_count() + new_document.line_count() - 2U * lcs;
}

std::vector<record> generate(std::mt19937_64& random)
{
  std::uniform_int_distribution<std::size_t> count_distribution(0U, 10U);
  std::uniform_int_distribution<std::size_t> length_distribution(0U, 5U);
  std::uniform_int_distribution<unsigned int> byte_distribution(0U, 5U);
  std::bernoulli_distribution termination_distribution(0.8);

  const std::size_t count = count_distribution(random);
  std::vector<record> result;
  result.reserve(count);
  for (std::size_t index = 0; index < count; ++index) {
    record value;
    const std::size_t length = length_distribution(random);
    for (std::size_t byte = 0; byte < length; ++byte) {
      const unsigned int token = byte_distribution(random);
      value.bytes.push_back(token == 0U ? '\0' :
                            static_cast<char>('a' + token - 1U));
    }
    value.terminated = index + 1U < count || termination_distribution(random);
    result.push_back(std::move(value));
  }
  return result;
}

void verify_script(const linediff::comparison& value)
{
  std::size_t old_index = 0;
  std::size_t new_index = 0;
  bool insertion_seen = false;

  for (const linediff::edit& item : value.edits()) {
    TEST_CHECK_EQ(item.old_index, old_index);
    TEST_CHECK_EQ(item.new_index, new_index);

    switch (item.kind) {
    case linediff::edit_kind::equal:
      TEST_CHECK_EQ(value.old_document().line(old_index).bytes,
                    value.new_document().line(new_index).bytes);
      TEST_CHECK_EQ(value.old_document().line(old_index).terminated,
                    value.new_document().line(new_index).terminated);
      ++old_index;
      ++new_index;
      insertion_seen = false;
      break;
    case linediff::edit_kind::erase:
      TEST_CHECK(!insertion_seen);
      ++old_index;
      break;
    case linediff::edit_kind::insert:
      ++new_index;
      insertion_seen = true;
      break;
    }
  }

  TEST_CHECK_EQ(old_index, value.old_document().line_count());
  TEST_CHECK_EQ(new_index, value.new_document().line_count());
  TEST_CHECK_EQ(linediff::apply(value), value.new_document().bytes());

  std::size_t change_index = 0;
  std::size_t position = 0;
  while (position < value.edits().size()) {
    if (value.edits()[position].kind == linediff::edit_kind::equal) {
      ++position;
      continue;
    }
    TEST_CHECK(change_index < value.changes().size());
    const linediff::change& change = value.changes()[change_index++];
    TEST_CHECK_EQ(change.old_begin, value.edits()[position].old_index);
    TEST_CHECK_EQ(change.new_begin, value.edits()[position].new_index);
    std::size_t old_count = 0;
    std::size_t new_count = 0;
    while (position < value.edits().size() &&
           value.edits()[position].kind != linediff::edit_kind::equal) {
      if (value.edits()[position].kind == linediff::edit_kind::erase)
        ++old_count;
      else
        ++new_count;
      ++position;
    }
    TEST_CHECK_EQ(change.old_count, old_count);
    TEST_CHECK_EQ(change.new_count, new_count);
  }
  TEST_CHECK_EQ(change_index, value.changes().size());
}

} // namespace

int main()
{
  test_support::suite tests;

  tests.run("20000 randomized scripts are shortest and replayable", [] {
    std::mt19937_64 random(UINT64_C(0x5a455050454c494e));
    for (std::size_t iteration = 0; iteration < 20000U; ++iteration) {
      const std::vector<record> old_records = generate(random);
      const std::vector<record> new_records = generate(random);
      const std::string old_bytes = encode(old_records);
      const std::string new_bytes = encode(new_records);

      const auto value = linediff::compare(old_bytes, new_bytes);
      TEST_CHECK_EQ(value.edit_distance(),
                    oracle_distance(value.old_document(), value.new_document()));
      verify_script(value);

      const auto repeated = linediff::compare(old_bytes, new_bytes);
      TEST_CHECK_EQ(value.edit_distance(), repeated.edit_distance());
      TEST_CHECK_EQ(value.edits().size(), repeated.edits().size());
      for (std::size_t index = 0; index < value.edits().size(); ++index) {
        TEST_CHECK(value.edits()[index].kind == repeated.edits()[index].kind);
        TEST_CHECK_EQ(value.edits()[index].old_index,
                      repeated.edits()[index].old_index);
        TEST_CHECK_EQ(value.edits()[index].new_index,
                      repeated.edits()[index].new_index);
      }
    }
  });

  return tests.finish();
}
