// SPDX-License-Identifier: GPL-3.0-or-later
// CCRandomScreensaver - Copyright (C) 2026 Markus Debus, CITRO Computer
//
// version.h - Single place for the program version.
//
// File version and product version are always identical. Increase both
// together by changing the numbers below; everything else (version resource,
// About text in the settings dialog) is derived from these macros.

#pragma once

#define CCRS_VER_MAJOR 1
#define CCRS_VER_MINOR 0
#define CCRS_VER_PATCH 1
#define CCRS_VER_BUILD 0

// Numeric form for FILEVERSION / PRODUCTVERSION in the .rc file.
#define CCRS_VERSION_NUMBERS CCRS_VER_MAJOR, CCRS_VER_MINOR, CCRS_VER_PATCH, CCRS_VER_BUILD

// String forms. Kept as literals because rc.exe does not reliably support
// string concatenation of stringized macros.
#define CCRS_VERSION_STRING  "1.0.1.0"
#define CCRS_VERSION_WSTRING L"1.0.1"

#define CCRS_COPYRIGHT_STRING  "(c) 2026 Markus Debus, CITRO Computer"
#define CCRS_COPYRIGHT_WSTRING L"(c) 2026 Markus Debus, CITRO Computer"
