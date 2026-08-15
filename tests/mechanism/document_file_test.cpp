// SPDX-FileCopyrightText: 2026 Alexandr Savca <alexandr.savca89@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "test_support.h"

#include <liblinediff/document.h>
#include <liblinediff/error.h>

#include <filesystem>
#include <fstream>
#include <string>

namespace {

class temporary_file {
public:
  explicit temporary_file(const std::string& bytes)
  {
    static std::size_t serial = 0;
    path_ = std::filesystem::temp_directory_path() /
            ("liblinediff-document-file-test-" + std::to_string(++serial));
    std::ofstream output(path_, std::ios::binary);
    output.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    if (!output)
      throw std::runtime_error("cannot create test file");
  }

  ~temporary_file()
  {
    std::error_code ignored;
    std::filesystem::remove(path_, ignored);
  }

  const std::filesystem::path& path() const noexcept { return path_; }

private:
  std::filesystem::path path_;
};

} // namespace

int main()
{
  test_support::suite tests;

  tests.run("read_file preserves bytes", [] {
    const std::string input("a\0b\nlast", 8);
    temporary_file file(input);
    const auto value = linediff::document::read_file(file.path());
    TEST_CHECK_EQ(value.bytes(), input);
    TEST_CHECK_EQ(value.line_count(), 2U);
  });

  tests.run("read_file checks byte limit before reading", [] {
    temporary_file file("abcd");
    linediff::limits limits;
    limits.max_input_bytes = 3U;
    TEST_EXPECT_THROW(linediff::limit_error,
                      linediff::document::read_file(file.path(), limits));
  });

  tests.run("read_file reports missing paths", [] {
    const auto path = std::filesystem::temp_directory_path() /
                      "liblinediff-definitely-missing";
    TEST_EXPECT_THROW(std::system_error,
                      linediff::document::read_file(path));
  });

  return tests.finish();
}
