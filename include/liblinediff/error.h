// SPDX-FileCopyrightText: 2026 Alexandr Savca
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef LIBLINEDIFF_ERROR_H
#define LIBLINEDIFF_ERROR_H

#include <stdexcept>

#include <liblinediff/visibility.h>

namespace linediff {

/** Base class for errors reported by liblinediff. */
class LINEDIFF_API error : public std::runtime_error {
public:
  using std::runtime_error::runtime_error;

  /** Destroy the error. */
  ~error() override;
};

/** Error raised when an operation would exceed a configured resource limit. */
class LINEDIFF_API limit_error : public error {
public:
  using error::error;

  /** Destroy the resource-limit error. */
  ~limit_error() override;
};

} // namespace linediff

#endif
