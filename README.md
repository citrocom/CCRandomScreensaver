# CCRandomScreensaver

A Windows screensaver that shows a **random screensaver** from the ones installed on the
computer – every time the screensaver starts, and optionally switching to another one at a
fixed interval while it runs. Individual screensavers can be excluded in the settings.

CCRandomScreensaver does not draw anything itself. It behaves like a normal screensaver
towards Windows, but delegates the drawing to another screensaver, which it starts as a
child process.

![CCRandomScreensaver settings dialog](docs/settings.png)

## Features

- Picks a random screensaver from all installed `.scr` files
- **Exclusion list:** uncheck the screensavers that should never be shown. Newly
  installed screensavers take part automatically.
- **Switching:** optionally changes to another screensaver every *n* minutes
  (1 – 1440)
- **No repeats:** optionally never shows the same screensaver twice in a row – also
  across separate screensaver runs
- **Live preview** in the Windows *Screen Saver Settings* dialog (shows a random
  screensaver; can be replaced by a static symbol)
- From the settings dialog: preview a single screensaver, open its own settings, or
  test the random mode
- Robust: screensavers that fail to start are skipped automatically; if nothing is
  left, a black screen is shown
- The desktop stays hidden while switching (black cover window)
- 64-bit and 32-bit builds, no runtime dependencies, settings per user in the registry

## Requirements

- Windows 10 or Windows 11 (x64, x86; ARM64 via the x64 build)
- For building: Visual Studio 2022 or newer with the *Desktop development with C++*
  workload and CMake support – or MinGW-w64

## Installation

### With the install script

1. Copy `install.cmd` and the `.scr` file(s) (`CCRandomScreensaver-x64.scr` and/or
   `CCRandomScreensaver-x86.scr`) into one folder.
2. Run `install.cmd`. It asks for administrator rights, copies the matching build
   to the system folder as `CCRandomScreensaver.scr` and opens the Windows
   *Screen Saver Settings* dialog with CCRandomScreensaver selected.
3. Click **Settings...** to choose which screensavers take part, then **OK**.

### Manually

Copy `CCRandomScreensaver.scr` into `C:\Windows\System32` (64-bit build on 64-bit
Windows) and select it in the *Screen Saver Settings* dialog
(`control desk.cpl,,@screensaver`). Alternatively right-click the `.scr` file and choose
**Install**.

### Uninstallation

Run `uninstall.cmd`. It removes the file, deactivates the screensaver if
CCRandomScreensaver is the active one, and deletes the settings.

## Usage

Open the Windows *Screen Saver Settings*, select **CCRandomScreensaver** and click
**Settings...**:

| Control | Meaning |
|---|---|
| List | All screensavers found. Only **checked** ones are chosen. |
| Select all / Select none | Checks or unchecks all entries. |
| Preview | Starts the selected screensaver full screen (also: double-click). |
| Settings... | Opens the own settings dialog of the selected screensaver. |
| Test random | Starts CCRandomScreensaver with the current choices. This saves the choices; **Cancel** restores the previous ones. |
| Switch to another screensaver every *n* minutes | Changes the screensaver periodically while it runs. |
| Avoid showing the same screensaver twice in a row | Skips the previous screensaver as long as at least two are checked. |
| Show a live preview ... | Live preview in the small monitor of the Windows dialog (switching every 10 seconds if switching is enabled) or a static symbol. |
| Hide the desktop behind transparent screensavers | Checked (default): the desktop is never visible – a black background lies behind the running screensaver and is shown briefly when switching; screensavers that show the desktop (e.g. *Bubbles*) show black instead. Unchecked: such screensavers show the desktop, as when Windows starts them; the desktop is also visible for a moment when switching. |

All controls have tooltips.

## How it works

Windows starts a screensaver with a command line argument:

| Argument | Mode | What CCRandomScreensaver does |
|---|---|---|
| `/s` | Full screen | Starts a random screensaver with `/s` and waits until it ends |
| `/p <hwnd>` | Preview | Starts a random screensaver with `/p <hwnd>` |
| `/c[:<hwnd>]` or none | Settings | Shows its own settings dialog |

### Full screen mode

Windows regards the CCRandomScreensaver process as *the* screensaver: it is active as long
as this process runs. When it ends, the screensaver is over – and if *On resume, display
logon screen* is enabled, Windows locks the session at that moment. Therefore
CCRandomScreensaver always waits for the screensaver it started.

1. A black window covering all monitors hides the desktop.
2. A random screensaver is started as a child process with `/s`. As soon as its window
   is visible, the black window moves directly behind it: it can never hide the
   screensaver, but it always stays above all other windows. Whenever no screensaver is
   visible, the black window is – never the desktop.
3. When the child ends, CCRandomScreensaver decides why:
   - **user input since the start** (keyboard/mouse, determined with
     `GetLastInputInfo`) – the user dismissed the screensaver: CCRandomScreensaver ends
     too;
   - **no input, ended within 3 seconds** – the screensaver does not work: it is skipped
     for this run and another one is chosen;
   - **no input, ran longer** – it ended on its own: the next one is chosen.
4. With switching enabled, the current screensaver is asked to close (`WM_CLOSE`) after
   the interval – or terminated if it does not react within 3 seconds – and then the
   next one starts (never the same one again, if there is an alternative). In between,
   the screen is black for a moment.
5. If no screensaver is left (none checked, or all failed), the black window acts as a
   blank screensaver until the next input.

Some screensavers show the desktop as their background – *Bubbles*, for example, takes
a picture of the screen when it starts. With the black window in place, they show black.
With *Hide the desktop behind transparent screensavers* turned off, the black window is
not shown at all (except as the blank screensaver of step 5): such screensavers show the
desktop, and the desktop is visible for a moment when switching. Closing the current
screensaver before starting the next one makes sure the next one never takes a picture
of its predecessor.

A screensaver started during switching does not always get the keyboard focus (Windows
restricts which processes may take the foreground). So that a key press still ends the
screensaver reliably, CCRandomScreensaver watches the keyboard itself (low-level
keyboard hook on its own thread) and ends on any key press.

The child process runs inside a Windows *job object* with *kill on close*. If
CCRandomScreensaver ends for whatever reason – even if it is killed – Windows ends the
child as well. No screensaver can be left running in the background.

### Preview mode

The Windows dialog may end a preview in different ways: it terminates the preview
process, closes the preview window, or simply starts the next preview into the same
window. CCRandomScreensaver handles all of them, so that exactly one preview draws
into the window:

- Only the newest CCRandomScreensaver preview per preview window runs; an older one
  ends as soon as a newer one starts.
- When a preview starts, leftovers of earlier previews in the window are closed.
- The preview ends as soon as another program draws into the window.
- If the screensaver shown in the preview is closed from outside, the preview ends
  instead of starting the next random screensaver. Only a screensaver that ends within
  3 seconds without ever showing a window counts as "does not support the preview" and
  is replaced by another one.

### Which screensavers are found

The same folders Windows uses:

1. the native system folder (`System32`; for the 32-bit build on 64-bit Windows the
   real 64-bit folder via `Sysnative`),
2. `SysWOW64` (32-bit screensavers on 64-bit Windows),
3. the Windows folder.

If a file name exists in several folders, the first one is used. The name shown is read
from the screensaver itself (string resource 1 – the same name Windows shows); if it has
none, the file name is used. CCRandomScreensaver never lists itself, not even a renamed
copy.

### Settings

Stored per user under `HKEY_CURRENT_USER\Software\CITRO Computer\CCRandomScreensaver`:

| Value | Type | Default | Meaning |
|---|---|---|---|
| `Excluded` | REG_MULTI_SZ | – | Excluded screensavers (lower-case file names, e.g. `bubbles.scr`) |
| `RotateEnabled` | REG_DWORD | 0 | 1 = switch periodically |
| `RotateMinutes` | REG_DWORD | 10 | Switching interval (1 – 1440) |
| `AvoidRepeat` | REG_DWORD | 1 | 1 = no repeats |
| `LivePreview` | REG_DWORD | 1 | 1 = live preview in the Windows dialog |
| `HideDesktop` | REG_DWORD | 1 | 1 = black background behind the running screensaver |
| `LastScreensaver` | REG_SZ | – | Screensaver shown last (for "no repeats") |

Exclusions are stored by file name and remain in place even if a screensaver is
uninstalled and installed again later.

## Notes

- **Screensavers that misbehave in the preview:** some (mostly older) screensavers ignore
  the `/p` argument and start full screen when the Windows dialog asks for a preview.
  Exclude them, or turn off *Show a live preview*.
- **Screensavers with their own password prompt** (Windows 9x era) are not supported by
  modern Windows anyway; locking is handled by Windows itself (see above).
- **Photos screensaver:** `PhotoScreensaver.scr` uses its own settings (folder, speed);
  set them via **Settings...** in the CCRandomScreensaver dialog.
- **Troubleshooting:** CCRandomScreensaver writes diagnostic messages via
  `OutputDebugString`; they can be watched with Sysinternals *DebugView*.

## Building

### Visual Studio (recommended)

`build.cmd` builds the x64 and x86 release versions and collects everything in `dist\`:

```cmd
build.cmd
```

Or manually:

```cmd
cmake -S . -B build\x64 -A x64
cmake --build build\x64 --config Release
```

The project can also be opened directly in Visual Studio via *File → Open → Folder*
(CMake support).

The static C/C++ runtime is used, so the `.scr` file runs without the Visual C++
Redistributable.

### MinGW-w64

```sh
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=x86_64-w64-mingw32-g++ \
      -DCMAKE_RC_COMPILER=x86_64-w64-mingw32-windres -DCMAKE_SYSTEM_NAME=Windows
cmake --build build
```

### Version number

The version is defined in `res/version.h`. File version and product version are always
identical; when increasing the version, also update `VERSION` in `CMakeLists.txt` and the
version in `res/CCRandomScreensaver.manifest`.

## Project structure

```
CCRandomScreensaver/
├── CMakeLists.txt          build definition (MSVC and MinGW)
├── build.cmd               builds x64 + x86 and fills dist\
├── install.cmd             installs the screensaver (administrator)
├── uninstall.cmd           removes screensaver and settings
├── res/
│   ├── CCRandomScreensaver.rc        dialog, name, icon, version information
│   ├── CCRandomScreensaver.manifest  visual styles, DPI awareness
│   ├── CCRandomScreensaver.ico       icon
│   ├── resource.h                    resource IDs
│   └── version.h                     version number
└── src/
    ├── main.cpp            entry point, command line
    ├── SaverModes.cpp/.h   full screen and preview mode, random selection
    ├── ChildSaver.cpp/.h   child process (job object, polite closing)
    ├── ScreensaverList.cpp/.h  finding installed screensavers
    ├── ConfigDialog.cpp/.h settings dialog
    ├── Settings.cpp/.h     registry settings
    └── Common.cpp/.h       helpers
```

## License

Copyright (C) 2026 Markus Debus, CITRO Computer

CCRandomScreensaver is free software: you can redistribute it and/or modify it under the
terms of the GNU General Public License as published by the Free Software Foundation,
either version 3 of the License, or (at your option) any later version – with an
additional attribution requirement according to section 7(b) of the GPL. See
[LICENSE](LICENSE) and [NOTICE](NOTICE).
