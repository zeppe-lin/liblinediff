// SPDX-FileCopyrightText: 2026 Alexandr Savca <alexandr.savca89@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "test_support.h"

#include <liblinediff/compare.h>
#include <liblinediff/render.h>

#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

struct record {
  linediff::unified_record_kind kind;
  std::string bytes;
};

class recording_sink final : public linediff::unified_sink {
public:
  void write(linediff::unified_record_kind kind,
             std::string_view bytes) override
  {
    records.push_back(record{kind, std::string(bytes)});
  }

  std::string joined() const
  {
    std::string output;
    for (const record& value : records)
      output.append(value.bytes);
    return output;
  }

  std::vector<record> records;
};

linediff::unified_options options(std::size_t context = 3U)
{
  linediff::unified_options result;
  result.old_label = "old";
  result.new_label = "new";
  result.context = context;
  return result;
}

void check_record(const record& value, linediff::unified_record_kind kind,
                  const std::string& bytes)
{
  TEST_CHECK_EQ(value.kind, kind);
  TEST_CHECK_EQ(value.bytes, bytes);
}

class throwing_sink final : public linediff::unified_sink {
public:
  void write(linediff::unified_record_kind,
             std::string_view) override
  {
    throw std::runtime_error("sink failure");
  }
};

} // namespace

int main()
{
  test_support::suite tests;

  tests.run("identical input emits no records", [] {
    recording_sink sink;
    linediff::write_unified(linediff::compare("a\n", "a\n"), sink,
                            options());
    TEST_CHECK(sink.records.empty());
  });

  tests.run("replacement records retain semantic order", [] {
    recording_sink sink;
    linediff::write_unified(linediff::compare("a\n", "b\n"), sink,
                            options());
    TEST_CHECK_EQ(sink.records.size(), 5U);
    check_record(sink.records[0], linediff::unified_record_kind::old_header,
                 "--- old\n");
    check_record(sink.records[1], linediff::unified_record_kind::new_header,
                 "+++ new\n");
    check_record(sink.records[2], linediff::unified_record_kind::hunk_header,
                 "@@ -1 +1 @@\n");
    check_record(sink.records[3], linediff::unified_record_kind::deletion,
                 "-a\n");
    check_record(sink.records[4], linediff::unified_record_kind::insertion,
                 "+b\n");
  });

  tests.run("source prefixes do not determine record kinds", [] {
    recording_sink sink;
    linediff::write_unified(
        linediff::compare("--- old-like\n+removed\nkept\n",
                          "+++ new-like\n-inserted\nkept\n"),
        sink, options(1U));
    TEST_CHECK_EQ(sink.records.size(), 8U);
    check_record(sink.records[3], linediff::unified_record_kind::deletion,
                 "---- old-like\n");
    check_record(sink.records[4], linediff::unified_record_kind::deletion,
                 "-+removed\n");
    check_record(sink.records[5], linediff::unified_record_kind::insertion,
                 "++++ new-like\n");
    check_record(sink.records[6], linediff::unified_record_kind::insertion,
                 "+-inserted\n");
    check_record(sink.records[7], linediff::unified_record_kind::context,
                 " kept\n");
  });

  tests.run("unterminated lines emit separate markers", [] {
    recording_sink sink;
    linediff::write_unified(linediff::compare("a", "b"), sink, options());
    TEST_CHECK_EQ(sink.records.size(), 7U);
    check_record(sink.records[3], linediff::unified_record_kind::deletion,
                 "-a\n");
    check_record(sink.records[4], linediff::unified_record_kind::no_newline,
                 "\\ No newline at end of file\n");
    check_record(sink.records[5], linediff::unified_record_kind::insertion,
                 "+b\n");
    check_record(sink.records[6], linediff::unified_record_kind::no_newline,
                 "\\ No newline at end of file\n");
  });

  tests.run("record concatenation equals plain renderer", [] {
    const auto value = linediff::compare(
        "a\nb\nc\nd\ne\nf\ng\n", "A\nb\nc\nd\ne\nf\nG\n");
    recording_sink sink;
    linediff::write_unified(value, sink, options(1U));
    TEST_CHECK_EQ(sink.joined(), linediff::render_unified(value, options(1U)));
  });

  tests.run("every emitted record is newline terminated", [] {
    recording_sink sink;
    linediff::write_unified(linediff::compare("a", "b"), sink, options());
    for (const record& value : sink.records) {
      TEST_CHECK(!value.bytes.empty());
      TEST_CHECK_EQ(value.bytes.back(), '\n');
    }
  });

  tests.run("NUL bytes survive semantic streaming", [] {
    recording_sink sink;
    linediff::write_unified(
        linediff::compare(std::string("a\0b\n", 4),
                          std::string("a\0c\n", 4)),
        sink, options());
    check_record(sink.records[3], linediff::unified_record_kind::deletion,
                 std::string("-a\0b\n", 5));
    check_record(sink.records[4], linediff::unified_record_kind::insertion,
                 std::string("+a\0c\n", 5));
  });

  tests.run("sink exceptions propagate", [] {
    throwing_sink sink;
    TEST_EXPECT_THROW(std::runtime_error,
                      linediff::write_unified(
                          linediff::compare("a\n", "b\n"), sink,
                          options()));
  });

  return tests.finish();
}
