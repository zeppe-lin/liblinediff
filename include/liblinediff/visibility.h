// SPDX-FileCopyrightText: 2026 Alexandr Savca
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef LIBLINEDIFF_VISIBILITY_H
#define LIBLINEDIFF_VISIBILITY_H

#if defined(_WIN32) || defined(__CYGWIN__)
#if defined(LINEDIFF_BUILDING_LIBRARY)
#define LINEDIFF_API __declspec(dllexport)
#else
#define LINEDIFF_API __declspec(dllimport)
#endif
#elif defined(__GNUC__) || defined(__clang__)
#define LINEDIFF_API __attribute__((visibility("default")))
#else
#define LINEDIFF_API
#endif

#endif
