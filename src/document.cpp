// SPDX-FileCopyrightText: 2026 Alexandr Savca
// SPDX-License-Identifier: GPL-3.0-or-later

#include <liblinediff/document.h>
#include <liblinediff/error.h>

#include <fstream>
#include <iterator>
#include <system_error>

namespace linediff {
namespace {

std::uint64_t hash_bytes(std::string_view value) noexcept
{
  std::uint64_t hash = UINT64_C(14695981039346656037);
  for (const unsigned char byte : value) {
    hash ^= byte;
    hash *= UINT64_C(1099511628211);
  }
  return hash;
}

} // namespace

document document::parse(std::string bytes, const limits& resource_limits)
{
  if (bytes.size() > resource_limits.max_input_bytes)
    throw limit_error("line document exceeds byte limit");

  document result;
  result.bytes_ = std::move(bytes);

  std::size_t begin = 0;
  while (begin < result.bytes_.size()) {
    if (result.lines_.size() >= resource_limits.max_lines)
      throw limit_error("line document exceeds line limit");

    const std::size_t newline = result.bytes_.find('\n', begin);
    if (newline == std::string::npos) {
      const std::size_t size = result.bytes_.size() - begin;
      result.lines_.push_back({
          begin,
          size,
          false,
          hash_bytes(std::string_view(result.bytes_).substr(begin, size)),
      });
      break;
    }

    const std::size_t size = newline - begin;
    result.lines_.push_back({
        begin,
        size,
        true,
        hash_bytes(std::string_view(result.bytes_).substr(begin, size)),
    });
    begin = newline + 1U;
  }

  return result;
}

document document::read_file(const std::filesystem::path& path,
                             const limits& resource_limits)
{
  std::error_code error_code;
  const std::uintmax_t size = std::filesystem::file_size(path, error_code);
  if (error_code)
    throw std::system_error(error_code, "file size: " + path.string());
  if (size > resource_limits.max_input_bytes)
    throw limit_error("file exceeds line document byte limit: " +
                      path.string());

  std::ifstream input(path, std::ios::binary);
  if (!input)
    throw error("cannot open " + path.string());

  std::string bytes;
  bytes.reserve(static_cast<std::size_t>(size));
  bytes.assign(std::istreambuf_iterator<char>(input),
               std::istreambuf_iterator<char>());
  if (!input.eof() && input.fail())
    throw error("cannot read " + path.string());
  if (bytes.size() > resource_limits.max_input_bytes)
    throw limit_error("file grew beyond line document byte limit: " +
                      path.string());

  return parse(std::move(bytes), resource_limits);
}

const std::string& document::bytes() const noexcept
{
  return bytes_;
}

std::size_t document::line_count() const noexcept
{
  return lines_.size();
}

line_view document::line(std::size_t index) const
{
  const line_index& value = lines_.at(index);
  return {
      std::string_view(bytes_).substr(value.begin, value.size),
      value.terminated,
  };
}

bool same_line(const document& lhs, std::size_t lhs_index,
               const document& rhs, std::size_t rhs_index) noexcept
{
  if (lhs_index >= lhs.lines_.size() || rhs_index >= rhs.lines_.size())
    return false;

  const document::line_index& left = lhs.lines_[lhs_index];
  const document::line_index& right = rhs.lines_[rhs_index];
  return left.terminated == right.terminated &&
         left.hash == right.hash &&
         std::string_view(lhs.bytes_).substr(left.begin, left.size) ==
             std::string_view(rhs.bytes_).substr(right.begin, right.size);
}

} // namespace linediff
