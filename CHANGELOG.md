# Changelog

## 1.0.1 – 2026-12-14

Fixes for the preview in the Windows Screen Saver Settings dialog.

- When the dialog switched to another screensaver, the preview did not end but started
  the next random screensaver – the random preview stayed visible
- Heavy flicker when two previews drew into the preview window at the same time
  (preview started twice, or a new preview started without the old one being stopped)
- Only the newest preview per preview window runs now; it ends as soon as another
  preview takes over the window, and leftovers of earlier previews are removed
- The static preview symbol follows the same rules

## 1.0.0 – 2026-12-14

First release.

- Starts a random installed screensaver in full screen mode (`/s`)
- Exclusion list in the settings dialog; new screensavers are included automatically
- Optional switching to another screensaver every 1 – 1440 minutes
- Optional "no repeats" (also across separate runs)
- Live preview in the Windows Screen Saver Settings dialog, or a static symbol
- Settings dialog: preview a single screensaver, open its settings, test the random mode;
  tooltips for all controls
- Broken screensavers are skipped; black screen if nothing is left
- Child screensaver runs in a job object and can never outlive CCRandomScreensaver
- x64 and x86 builds, install/uninstall scripts
