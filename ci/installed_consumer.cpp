// SPDX-FileCopyrightText: 2026 Alexandr Savca <alexandr.savca89@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <liblinediff/liblinediff.h>

#include <string>
#include <string_view>

namespace {

class counting_sink final : public linediff::unified_sink {
public:
  void write(linediff::unified_record_kind, std::string_view bytes) override
  {
    serialized.append(bytes.data(), bytes.size());
  }

  std::string serialized;
};

} // namespace

int main()
{
  const auto value = linediff::compare("old\n", "new\n");
  if (value.edit_distance() != 2U)
    return 1;
  if (linediff::apply(value) != "new\n")
    return 2;

  counting_sink sink;
  linediff::write_unified(value, sink);
  if (sink.serialized != linediff::render_unified(value))
    return 3;

  const auto conflicts = linediff::render_conflicts(value);
  if (conflicts.conflicts != 1U)
    return 4;

  return 0;
}
