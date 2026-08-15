// SPDX-FileCopyrightText: 2026 Alexandr Savca <alexandr.savca89@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <liblinediff/compare.h>
#include <liblinediff/document.h>
#include <liblinediff/render.h>

#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <string>

int main(int argc, char** argv)
{
  if (argc != 6) {
    std::cerr << "usage: render-helper old new old-label new-label context\n";
    return 2;
  }

  try {
    linediff::unified_options options;
    options.old_label = argv[3];
    options.new_label = argv[4];
    options.context = static_cast<std::size_t>(std::stoull(argv[5]));

    const linediff::document old_document =
        linediff::document::read_file(std::filesystem::path(argv[1]));
    const linediff::document new_document =
        linediff::document::read_file(std::filesystem::path(argv[2]));
    const auto value = linediff::compare(old_document, new_document);
    const std::string output = linediff::render_unified(value, options);
    std::cout.write(output.data(), static_cast<std::streamsize>(output.size()));
    return std::cout ? 0 : 1;
  } catch (const std::exception& exception) {
    std::cerr << "render-helper: " << exception.what() << '\n';
    return 1;
  }
}
