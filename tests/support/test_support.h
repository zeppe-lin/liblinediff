// SPDX-FileCopyrightText: 2026 Alexandr Savca
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef LIBLINEDIFF_TEST_SUPPORT_H
#define LIBLINEDIFF_TEST_SUPPORT_H

#include <exception>
#include <functional>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace test_support {

class suite {
public:
  template <typename Function>
  void run(const std::string& name, Function&& function)
  {
    ++count_;
    try {
      std::invoke(std::forward<Function>(function));
      std::cout << "ok " << count_ << " - " << name << '\n';
    } catch (const std::exception& exception) {
      ++failed_;
      std::cout << "not ok " << count_ << " - " << name << '\n';
      std::cout << "# " << exception.what() << '\n';
    } catch (...) {
      ++failed_;
      std::cout << "not ok " << count_ << " - " << name << '\n';
      std::cout << "# unknown exception\n";
    }
  }

  int finish() const
  {
    std::cout << "1.." << count_ << '\n';
    return failed_ == 0U ? 0 : 1;
  }

private:
  std::size_t count_{0};
  std::size_t failed_{0};
};

inline void fail(const char* expression, const char* file, int line,
                 const std::string& detail = {})
{
  std::ostringstream message;
  message << file << ':' << line << ": check failed: " << expression;
  if (!detail.empty())
    message << " (" << detail << ')';
  throw std::runtime_error(message.str());
}

template <typename Exception, typename Function>
void expect_throw(Function&& function, const char* expression,
                  const char* file, int line)
{
  try {
    std::invoke(std::forward<Function>(function));
  } catch (const Exception&) {
    return;
  } catch (const std::exception& exception) {
    fail(expression, file, line,
         std::string("unexpected exception: ") + exception.what());
  }
  fail(expression, file, line, "exception was not thrown");
}

} // namespace test_support

#define TEST_CHECK(expression)                                                \
  do {                                                                        \
    if (!(expression))                                                        \
      ::test_support::fail(#expression, __FILE__, __LINE__);                  \
  } while (false)

#define TEST_CHECK_EQ(lhs, rhs)                                               \
  do {                                                                        \
    const auto test_lhs = (lhs);                                              \
    const auto test_rhs = (rhs);                                              \
    if (!(test_lhs == test_rhs))                                              \
      ::test_support::fail(#lhs " == " #rhs, __FILE__, __LINE__);            \
  } while (false)

#define TEST_EXPECT_THROW(exception_type, expression)                         \
  ::test_support::expect_throw<exception_type>(                               \
      [&] { static_cast<void>(expression); }, #expression, __FILE__,          \
      __LINE__)

#endif
