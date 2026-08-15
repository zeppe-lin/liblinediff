// SPDX-FileCopyrightText: 2026 Alexandr Savca <alexandr.savca89@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "test_support.h"

#include <liblinediff/compare.h>
#include <liblinediff/error.h>

#include <string>

namespace {

void check_cursors(const linediff::comparison& value)
{
  std::size_t old_index = 0;
  std::size_t new_index = 0;
  for (const linediff::edit& item : value.edits()) {
    TEST_CHECK_EQ(item.old_index, old_index);
    TEST_CHECK_EQ(item.new_index, new_index);
    if (item.kind != linediff::edit_kind::insert)
      ++old_index;
    if (item.kind != linediff::edit_kind::erase)
      ++new_index;
  }
  TEST_CHECK_EQ(old_index, value.old_document().line_count());
  TEST_CHECK_EQ(new_index, value.new_document().line_count());
}

void check_canonical_changes(const linediff::comparison& value)
{
  bool insertion_seen = false;
  for (const linediff::edit& item : value.edits()) {
    if (item.kind == linediff::edit_kind::equal) {
      insertion_seen = false;
    } else if (item.kind == linediff::edit_kind::insert) {
      insertion_seen = true;
    } else {
      TEST_CHECK(!insertion_seen);
    }
  }
}

} // namespace

int main()
{
  test_support::suite tests;

  tests.run("empty documents are identical", [] {
    const auto value = linediff::compare("", "");
    TEST_CHECK(value.identical());
    TEST_CHECK_EQ(value.edit_distance(), 0U);
    TEST_CHECK(value.edits().empty());
    TEST_CHECK(value.changes().empty());
    TEST_CHECK_EQ(linediff::apply(value), std::string());
  });

  tests.run("identical documents contain equal operations", [] {
    const auto value = linediff::compare("a\nb\n", "a\nb\n");
    TEST_CHECK(value.identical());
    TEST_CHECK_EQ(value.edits().size(), 2U);
    TEST_CHECK(value.edits()[0].kind == linediff::edit_kind::equal);
    TEST_CHECK(value.edits()[1].kind == linediff::edit_kind::equal);
    check_cursors(value);
  });

  tests.run("insertion into empty is shortest", [] {
    const auto value = linediff::compare("", "a\nb\n");
    TEST_CHECK_EQ(value.edit_distance(), 2U);
    TEST_CHECK_EQ(value.changes().size(), 1U);
    TEST_CHECK_EQ(value.changes()[0].old_count, 0U);
    TEST_CHECK_EQ(value.changes()[0].new_count, 2U);
    TEST_CHECK_EQ(linediff::apply(value), std::string("a\nb\n"));
  });

  tests.run("deletion to empty is shortest", [] {
    const auto value = linediff::compare("a\nb\n", "");
    TEST_CHECK_EQ(value.edit_distance(), 2U);
    TEST_CHECK_EQ(value.changes().size(), 1U);
    TEST_CHECK_EQ(value.changes()[0].old_count, 2U);
    TEST_CHECK_EQ(value.changes()[0].new_count, 0U);
    TEST_CHECK(linediff::apply(value).empty());
  });

  tests.run("replacement is erase then insert", [] {
    const auto value = linediff::compare("a\n", "b\n");
    TEST_CHECK_EQ(value.edit_distance(), 2U);
    TEST_CHECK_EQ(value.edits().size(), 2U);
    TEST_CHECK(value.edits()[0].kind == linediff::edit_kind::erase);
    TEST_CHECK(value.edits()[1].kind == linediff::edit_kind::insert);
    check_canonical_changes(value);
  });

  tests.run("common prefix and suffix are retained", [] {
    const auto value = linediff::compare(
        "prefix\nold\nsuffix\n", "prefix\nnew\nsuffix\n");
    TEST_CHECK_EQ(value.edit_distance(), 2U);
    TEST_CHECK_EQ(value.changes().size(), 1U);
    TEST_CHECK_EQ(value.changes()[0].old_begin, 1U);
    TEST_CHECK_EQ(value.changes()[0].new_begin, 1U);
    TEST_CHECK_EQ(linediff::apply(value),
                  std::string("prefix\nnew\nsuffix\n"));
  });

  tests.run("termination state participates in equality", [] {
    const auto value = linediff::compare("a", "a\n");
    TEST_CHECK_EQ(value.edit_distance(), 2U);
    TEST_CHECK_EQ(linediff::apply(value), std::string("a\n"));
  });

  tests.run("CR bytes participate in equality", [] {
    const auto value = linediff::compare("a\r\n", "a\n");
    TEST_CHECK_EQ(value.edit_distance(), 2U);
  });

  tests.run("NUL bytes participate in equality", [] {
    const std::string old_bytes("a\0b\n", 4);
    const std::string new_bytes("a\0c\n", 4);
    const auto value = linediff::compare(old_bytes, new_bytes);
    TEST_CHECK_EQ(value.edit_distance(), 2U);
    TEST_CHECK_EQ(linediff::apply(value), new_bytes);
  });

  tests.run("repeated lines are deterministic", [] {
    const auto first = linediff::compare("a\nb\na\n", "a\na\nb\n");
    const auto second = linediff::compare("a\nb\na\n", "a\na\nb\n");
    TEST_CHECK_EQ(first.edit_distance(), second.edit_distance());
    TEST_CHECK_EQ(first.edits().size(), second.edits().size());
    for (std::size_t index = 0; index < first.edits().size(); ++index) {
      TEST_CHECK(first.edits()[index].kind == second.edits()[index].kind);
      TEST_CHECK_EQ(first.edits()[index].old_index,
                    second.edits()[index].old_index);
      TEST_CHECK_EQ(first.edits()[index].new_index,
                    second.edits()[index].new_index);
    }
  });

  tests.run("multiple changes are grouped", [] {
    const auto value = linediff::compare(
        "a\nkeep\nb\n", "x\nkeep\ny\n");
    TEST_CHECK_EQ(value.changes().size(), 2U);
    TEST_CHECK_EQ(value.changes()[0].old_begin, 0U);
    TEST_CHECK_EQ(value.changes()[1].old_begin, 2U);
  });

  tests.run("all operation cursors are normalized", [] {
    const auto value = linediff::compare(
        "a\nb\nc\nd\n", "x\na\nc\ny\nd\nz\n");
    check_cursors(value);
    check_canonical_changes(value);
    TEST_CHECK_EQ(linediff::apply(value), value.new_document().bytes());
  });

  tests.run("small trace limit rejects a hard comparison", [] {
    linediff::limits limits;
    limits.max_trace_bytes = 1U;
    TEST_EXPECT_THROW(linediff::limit_error,
                      linediff::compare("a\nb\n", "x\ny\n", limits));
  });

  tests.run("large equal prefix avoids large trace", [] {
    std::string old_bytes;
    for (std::size_t index = 0; index < 10000U; ++index)
      old_bytes += "same\n";
    std::string new_bytes = old_bytes;
    old_bytes += "old\n";
    new_bytes += "new\n";
    const auto value = linediff::compare(old_bytes, new_bytes);
    TEST_CHECK_EQ(value.edit_distance(), 2U);
    TEST_CHECK_EQ(linediff::apply(value), new_bytes);
  });

  return tests.finish();
}
