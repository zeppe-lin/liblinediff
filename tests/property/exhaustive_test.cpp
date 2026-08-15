// SPDX-FileCopyrightText: 2026 Alexandr Savca <alexandr.savca89@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "test_support.h"

#include <liblinediff/compare.h>

#include <algorithm>
#include <cstddef>
#include <set>
#include <string>
#include <vector>

namespace {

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

void generate_records(std::size_t target_count,
                      std::vector<std::string>& records,
                      std::set<std::string>& documents)
{
  static const std::vector<std::string> tokens{"", "a", "b"};
  if (records.size() == target_count) {
    std::string bytes;
    for (std::size_t index = 0; index < records.size(); ++index) {
      bytes += records[index];
      if (index + 1U < records.size())
        bytes.push_back('\n');
    }
    documents.insert(bytes);
    if (!records.empty()) {
      bytes.push_back('\n');
      documents.insert(bytes);
    }
    return;
  }

  for (const std::string& token : tokens) {
    records.push_back(token);
    generate_records(target_count, records, documents);
    records.pop_back();
  }
}

std::vector<std::string> all_documents()
{
  std::set<std::string> unique;
  unique.insert("");
  std::vector<std::string> records;
  for (std::size_t count = 1U; count <= 4U; ++count)
    generate_records(count, records, unique);
  return {unique.begin(), unique.end()};
}

} // namespace

int main()
{
  test_support::suite tests;

  tests.run("all small documents produce shortest replayable scripts", [] {
    const std::vector<std::string> documents = all_documents();
    TEST_CHECK(documents.size() > 100U);

    for (const std::string& old_bytes : documents) {
      for (const std::string& new_bytes : documents) {
        const auto value = linediff::compare(old_bytes, new_bytes);
        TEST_CHECK_EQ(
            value.edit_distance(),
            oracle_distance(value.old_document(), value.new_document()));
        TEST_CHECK_EQ(linediff::apply(value), new_bytes);
      }
    }
  });

  return tests.finish();
}
