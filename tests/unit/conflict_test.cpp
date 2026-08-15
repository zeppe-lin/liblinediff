// SPDX-FileCopyrightText: 2026 Alexandr Savca <alexandr.savca89@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "test_support.h"

#include <liblinediff/compare.h>
#include <liblinediff/render.h>

#include <string>

namespace {

linediff::conflict_options options()
{
  linediff::conflict_options result;
  result.old_label = "local";
  result.new_label = "incoming";
  return result;
}

} // namespace

int main()
{
  test_support::suite tests;

  tests.run("identical documents contain no conflict", [] {
    const auto result = linediff::render_conflicts(
        linediff::compare("a\n", "a\n"), options());
    TEST_CHECK_EQ(result.text, std::string("a\n"));
    TEST_CHECK_EQ(result.conflicts, 0U);
  });

  tests.run("replacement marks both sides", [] {
    const auto result = linediff::render_conflicts(
        linediff::compare("a\n", "b\n"), options());
    TEST_CHECK_EQ(result.text,
                  std::string("<<<<<<< local\n"
                              "a\n"
                              "=======\n"
                              "b\n"
                              ">>>>>>> incoming\n"));
    TEST_CHECK_EQ(result.conflicts, 1U);
  });

  tests.run("insertion retains empty old side", [] {
    const auto result = linediff::render_conflicts(
        linediff::compare("a\n", "a\nb\n"), options());
    TEST_CHECK_EQ(result.text,
                  std::string("a\n"
                              "<<<<<<< local\n"
                              "=======\n"
                              "b\n"
                              ">>>>>>> incoming\n"));
    TEST_CHECK_EQ(result.conflicts, 1U);
  });

  tests.run("deletion retains empty new side", [] {
    const auto result = linediff::render_conflicts(
        linediff::compare("a\nb\n", "a\n"), options());
    TEST_CHECK_EQ(result.text,
                  std::string("a\n"
                              "<<<<<<< local\n"
                              "b\n"
                              "=======\n"
                              ">>>>>>> incoming\n"));
    TEST_CHECK_EQ(result.conflicts, 1U);
  });

  tests.run("multiple changes produce multiple blocks", [] {
    const auto result = linediff::render_conflicts(
        linediff::compare("a\nkeep\nb\n", "x\nkeep\ny\n"), options());
    TEST_CHECK_EQ(result.conflicts, 2U);
    const std::size_t first = result.text.find("<<<<<<< local");
    TEST_CHECK(first != std::string::npos);
    TEST_CHECK(result.text.find("<<<<<<< local", first + 1U) !=
               std::string::npos);
  });

  tests.run("unterminated sides do not consume markers", [] {
    const auto result = linediff::render_conflicts(
        linediff::compare("a", "b"), options());
    TEST_CHECK_EQ(result.text,
                  std::string("<<<<<<< local\n"
                              "a\n"
                              "=======\n"
                              "b\n"
                              ">>>>>>> incoming\n"));
  });

  tests.run("empty to unterminated insertion is marked", [] {
    const auto result = linediff::render_conflicts(
        linediff::compare("", "a"), options());
    TEST_CHECK_EQ(result.text,
                  std::string("<<<<<<< local\n"
                              "=======\n"
                              "a\n"
                              ">>>>>>> incoming\n"));
  });

  tests.run("labels escape marker-breaking bytes", [] {
    linediff::conflict_options value;
    value.old_label = "old\nname";
    value.new_label = "new\tname";
    const auto result = linediff::render_conflicts(
        linediff::compare("a\n", "b\n"), value);
    TEST_CHECK(result.text.find("<<<<<<< old\\nname\n") == 0U);
    TEST_CHECK(result.text.find(">>>>>>> new\\tname\n") !=
               std::string::npos);
  });

  tests.run("NUL bytes survive conflict output", [] {
    const std::string old_bytes("a\0b", 3);
    const std::string new_bytes("a\0c", 3);
    const auto result = linediff::render_conflicts(
        linediff::compare(old_bytes, new_bytes), options());
    TEST_CHECK(result.text.find(old_bytes) != std::string::npos);
    TEST_CHECK(result.text.find(new_bytes) != std::string::npos);
  });

  return tests.finish();
}
