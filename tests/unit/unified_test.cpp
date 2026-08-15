// SPDX-FileCopyrightText: 2026 Alexandr Savca <alexandr.savca89@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "test_support.h"

#include <liblinediff/compare.h>
#include <liblinediff/render.h>

#include <limits>
#include <string>

namespace {

linediff::unified_options options(std::size_t context = 3U)
{
  linediff::unified_options result;
  result.old_label = "old";
  result.new_label = "new";
  result.context = context;
  return result;
}

} // namespace

int main()
{
  test_support::suite tests;

  tests.run("identical input renders no diff", [] {
    TEST_CHECK(linediff::render_unified(
                   linediff::compare("a\n", "a\n"), options())
                   .empty());
  });

  tests.run("single replacement", [] {
    TEST_CHECK_EQ(
        linediff::render_unified(linediff::compare("a\n", "b\n"),
                                 options()),
        std::string("--- old\n+++ new\n"
                    "@@ -1 +1 @@\n"
                    "-a\n+b\n"));
  });

  tests.run("insert into empty", [] {
    TEST_CHECK_EQ(
        linediff::render_unified(linediff::compare("", "a\n"), options()),
        std::string("--- old\n+++ new\n"
                    "@@ -0,0 +1 @@\n"
                    "+a\n"));
  });

  tests.run("delete to empty", [] {
    TEST_CHECK_EQ(
        linediff::render_unified(linediff::compare("a\n", ""), options()),
        std::string("--- old\n+++ new\n"
                    "@@ -1 +0,0 @@\n"
                    "-a\n"));
  });

  tests.run("unterminated old and new lines are marked", [] {
    TEST_CHECK_EQ(
        linediff::render_unified(linediff::compare("a", "b"), options()),
        std::string("--- old\n+++ new\n"
                    "@@ -1 +1 @@\n"
                    "-a\n"
                    "\\ No newline at end of file\n"
                    "+b\n"
                    "\\ No newline at end of file\n"));
  });

  tests.run("only new line is unterminated", [] {
    TEST_CHECK_EQ(
        linediff::render_unified(linediff::compare("a\n", "b"), options()),
        std::string("--- old\n+++ new\n"
                    "@@ -1 +1 @@\n"
                    "-a\n+b\n"
                    "\\ No newline at end of file\n"));
  });

  tests.run("zero context omits equal lines", [] {
    TEST_CHECK_EQ(
        linediff::render_unified(
            linediff::compare("a\nb\nc\n", "a\nx\nc\n"), options(0U)),
        std::string("--- old\n+++ new\n"
                    "@@ -2 +2 @@\n"
                    "-b\n+x\n"));
  });

  tests.run("one context line surrounds change", [] {
    TEST_CHECK_EQ(
        linediff::render_unified(
            linediff::compare("a\nb\nc\n", "a\nx\nc\n"), options(1U)),
        std::string("--- old\n+++ new\n"
                    "@@ -1,3 +1,3 @@\n"
                    " a\n-b\n+x\n c\n"));
  });

  tests.run("maximum context saturates at document bounds", [] {
    TEST_CHECK_EQ(
        linediff::render_unified(
            linediff::compare("a\nb\nc\n", "a\nx\nc\n"),
            options(std::numeric_limits<std::size_t>::max())),
        std::string("--- old\n+++ new\n"
                    "@@ -1,3 +1,3 @@\n"
                    " a\n-b\n+x\n c\n"));
  });

  tests.run("distant changes form separate hunks", [] {
    TEST_CHECK_EQ(
        linediff::render_unified(
            linediff::compare("a\nb\nc\nd\ne\nf\ng\n",
                              "A\nb\nc\nd\ne\nf\nG\n"),
            options(1U)),
        std::string("--- old\n+++ new\n"
                    "@@ -1,2 +1,2 @@\n"
                    "-a\n+A\n b\n"
                    "@@ -6,2 +6,2 @@\n"
                    " f\n-g\n+G\n"));
  });

  tests.run("overlapping context merges hunks", [] {
    const std::string output = linediff::render_unified(
        linediff::compare("a\nb\nc\nd\ne\n", "A\nb\nc\nd\nE\n"),
        options(2U));
    const std::size_t first = output.find("\n@@");
    TEST_CHECK(first != std::string::npos);
    TEST_CHECK_EQ(output.find("\n@@", first + 1U), std::string::npos);
  });

  tests.run("labels escape controls and backslashes", [] {
    linediff::unified_options value = options();
    value.old_label = "old\\name\n";
    value.new_label = std::string("new\t\x01", 5);
    const std::string output = linediff::render_unified(
        linediff::compare("a\n", "b\n"), value);
    TEST_CHECK(output.find("--- old\\\\name\\n\n") == 0U);
    TEST_CHECK(output.find("+++ new\\t\\x01\n") != std::string::npos);
  });

  tests.run("CR bytes are emitted exactly", [] {
    const std::string output = linediff::render_unified(
        linediff::compare("a\r\n", "b\r\n"), options());
    TEST_CHECK(output.find("-a\r\n") != std::string::npos);
    TEST_CHECK(output.find("+b\r\n") != std::string::npos);
  });

  tests.run("NUL bytes are emitted exactly", [] {
    const std::string old_bytes("a\0b\n", 4);
    const std::string new_bytes("a\0c\n", 4);
    const std::string output = linediff::render_unified(
        linediff::compare(old_bytes, new_bytes), options());
    TEST_CHECK(output.find(std::string("-a\0b\n", 5)) !=
               std::string::npos);
    TEST_CHECK(output.find(std::string("+a\0c\n", 5)) !=
               std::string::npos);
  });

  tests.run("large replacement has one hunk", [] {
    std::string old_bytes;
    std::string new_bytes;
    for (std::size_t index = 0; index < 1000U; ++index) {
      old_bytes += "old\n";
      new_bytes += "new\n";
    }
    const std::string output = linediff::render_unified(
        linediff::compare(old_bytes, new_bytes), options());
    const std::size_t first = output.find("\n@@");
    TEST_CHECK(first != std::string::npos);
    TEST_CHECK_EQ(output.find("\n@@", first + 1U), std::string::npos);
  });

  return tests.finish();
}
