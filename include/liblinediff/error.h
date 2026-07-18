// SPDX-FileCopyrightText: 2026 Alexandr Savca
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef LIBLINEDIFF_ERROR_H
#define LIBLINEDIFF_ERROR_H

#include <stdexcept>

namespace linediff {

/** Base class for errors reported by liblinediff. */
class error : public std::runtime_error {
public:
  using std::runtime_error::runtime_error;
};

/** Error raised when an operation would exceed a configured resource limit. */
class limit_error : public error {
public:
  using error::error;
};

} // namespace linediff

#endif
