// SPDX-FileCopyrightText: 2026 Alexandr Savca <alexandr.savca89@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "test_support.h"

#include <liblinediff/document.h>
#include <liblinediff/error.h>

#include <string>

int main()
{
  test_support::suite tests;

  tests.run("empty document has no lines", [] {
    const auto value = linediff::document::parse("");
    TEST_CHECK(value.bytes().empty());
    TEST_CHECK_EQ(value.line_count(), 0U);
  });

  tests.run("single terminated line", [] {
    const auto value = linediff::document::parse("alpha\n");
    TEST_CHECK_EQ(value.line_count(), 1U);
    TEST_CHECK_EQ(value.line(0).bytes, std::string_view("alpha"));
    TEST_CHECK(value.line(0).terminated);
  });

  tests.run("single unterminated line", [] {
    const auto value = linediff::document::parse("alpha");
    TEST_CHECK_EQ(value.line_count(), 1U);
    TEST_CHECK_EQ(value.line(0).bytes, std::string_view("alpha"));
    TEST_CHECK(!value.line(0).terminated);
  });

  tests.run("empty terminated lines are retained", [] {
    const auto value = linediff::document::parse("\n\n");
    TEST_CHECK_EQ(value.line_count(), 2U);
    TEST_CHECK(value.line(0).bytes.empty());
    TEST_CHECK(value.line(1).bytes.empty());
    TEST_CHECK(value.line(0).terminated);
    TEST_CHECK(value.line(1).terminated);
  });

  tests.run("final newline does not synthesize a line", [] {
    const auto value = linediff::document::parse("a\n");
    TEST_CHECK_EQ(value.line_count(), 1U);
  });

  tests.run("CR bytes are preserved", [] {
    const auto value = linediff::document::parse("a\r\nb\r");
    TEST_CHECK_EQ(value.line_count(), 2U);
    TEST_CHECK_EQ(value.line(0).bytes, std::string_view("a\r"));
    TEST_CHECK_EQ(value.line(1).bytes, std::string_view("b\r"));
  });

  tests.run("NUL bytes are ordinary line bytes", [] {
    const std::string input("a\0b\n", 4);
    const auto value = linediff::document::parse(input);
    TEST_CHECK_EQ(value.bytes(), input);
    TEST_CHECK_EQ(value.line_count(), 1U);
    TEST_CHECK_EQ(value.line(0).bytes.size(), 3U);
    TEST_CHECK(value.line(0).bytes[1] == '\0');
  });

  tests.run("invalid UTF-8 is not decoded", [] {
    const std::string input("\xff\xfe\n", 3);
    const auto value = linediff::document::parse(input);
    TEST_CHECK_EQ(value.bytes(), input);
    TEST_CHECK_EQ(value.line(0).bytes.size(), 2U);
  });

  tests.run("line access checks bounds", [] {
    const auto value = linediff::document::parse("a\n");
    TEST_EXPECT_THROW(std::out_of_range, value.line(1));
  });

  tests.run("byte limit is enforced", [] {
    linediff::limits limits;
    limits.max_input_bytes = 2U;
    TEST_EXPECT_THROW(linediff::limit_error,
                      linediff::document::parse("abc", limits));
  });

  tests.run("zero line limit rejects nonempty input", [] {
    linediff::limits limits;
    limits.max_lines = 0U;
    TEST_EXPECT_THROW(linediff::limit_error,
                      linediff::document::parse("a", limits));
  });

  tests.run("line limit counts terminated lines", [] {
    linediff::limits limits;
    limits.max_lines = 2U;
    TEST_CHECK_EQ(linediff::document::parse("a\nb\n", limits).line_count(),
                  2U);
    TEST_EXPECT_THROW(linediff::limit_error,
                      linediff::document::parse("a\nb\nc\n", limits));
  });

  return tests.finish();
}
