// SPDX-License-Identifier: GPL-3.0-or-later
// CCRandomScreensaver - Copyright (C) 2026 Markus Debus, CITRO Computer
//
// ConfigDialog.h - Settings dialog ("/c" mode).

#pragma once

#include <windows.h>

namespace ccrs {

// Shows the modal settings dialog. owner may be nullptr.
int RunConfigDialog(HINSTANCE instance, HWND owner);

}  // namespace ccrs
