// SPDX-FileCopyrightText: 2026 Alexandr Savca
// SPDX-License-Identifier: GPL-3.0-or-later

#include <liblinediff/liblinediff.h>

int main()
{
  const auto document = linediff::document::parse("line\n");
  return document.line_count() == 1U ? 0 : 1;
}
