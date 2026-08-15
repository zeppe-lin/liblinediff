// SPDX-FileCopyrightText: 2026 Alexandr Savca <alexandr.savca89@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "test_support.h"

#include <liblinediff/compare.h>
#include <liblinediff/document.h>
#include <liblinediff/error.h>

#include <string>

int main()
{
  test_support::suite tests;

  tests.run("byte limit accepts exact boundary", [] {
    linediff::limits limits;
    limits.max_input_bytes = 3U;
    TEST_CHECK_EQ(linediff::document::parse("abc", limits).bytes(),
                  std::string("abc"));
  });

  tests.run("line limit accepts exact boundary", [] {
    linediff::limits limits;
    limits.max_lines = 3U;
    TEST_CHECK_EQ(linediff::document::parse("a\nb\nc\n", limits).line_count(),
                  3U);
  });

  tests.run("zero trace permits identical input", [] {
    linediff::limits limits;
    limits.max_trace_bytes = 0U;
    TEST_CHECK(linediff::compare("a\nb\n", "a\nb\n", limits).identical());
  });

  tests.run("zero trace permits pure insertion", [] {
    linediff::limits limits;
    limits.max_trace_bytes = 0U;
    const auto value = linediff::compare("", "a\nb\n", limits);
    TEST_CHECK_EQ(value.edit_distance(), 2U);
  });

  tests.run("zero trace permits pure deletion", [] {
    linediff::limits limits;
    limits.max_trace_bytes = 0U;
    const auto value = linediff::compare("a\nb\n", "", limits);
    TEST_CHECK_EQ(value.edit_distance(), 2U);
  });

  tests.run("frontier allocation is bounded", [] {
    linediff::limits limits;
    limits.max_trace_bytes = sizeof(std::ptrdiff_t);
    TEST_EXPECT_THROW(linediff::limit_error,
                      linediff::compare("a\n", "b\n", limits));
  });

  tests.run("trace budget includes live frontier and snapshots", [] {
    constexpr std::size_t frontier_entries = 7U;
    constexpr std::size_t required_rows = 3U;
    const std::size_t required =
        frontier_entries * sizeof(std::ptrdiff_t) * required_rows;

    linediff::limits exact;
    exact.max_trace_bytes = required;
    TEST_CHECK_EQ(linediff::compare("a\n", "b\n", exact).edit_distance(),
                  2U);

    linediff::limits short_budget;
    short_budget.max_trace_bytes = required - 1U;
    TEST_EXPECT_THROW(linediff::limit_error,
                      linediff::compare("a\n", "b\n", short_budget));
  });

  tests.run("trace growth is bounded", [] {
    linediff::limits limits;
    limits.max_trace_bytes = 1024U;
    std::string old_bytes;
    std::string new_bytes;
    for (std::size_t index = 0; index < 32U; ++index) {
      old_bytes += "old" + std::to_string(index) + "\n";
      new_bytes += "new" + std::to_string(index) + "\n";
    }
    TEST_EXPECT_THROW(linediff::limit_error,
                      linediff::compare(old_bytes, new_bytes, limits));
  });

  tests.run("large common regions leave a small middle", [] {
    linediff::limits limits;
    limits.max_trace_bytes = 4096U;
    std::string prefix;
    for (std::size_t index = 0; index < 50000U; ++index)
      prefix += "same\n";
    const auto value = linediff::compare(prefix + "old\n",
                                         prefix + "new\n", limits);
    TEST_CHECK_EQ(value.edit_distance(), 2U);
  });

  return tests.finish();
}
