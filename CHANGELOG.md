# Changelog

## 0.1.7 - 2026-12-24

- Persist the vertical mirror setting in NVS across power cycles
- Add `TftScreen::set_view_position(x, y)` for moving the 128x128 viewport
- Add viewport position clamping tests

## 0.1.6 - 2026-12-21

- Shorten the update-available label to "新版本" to fit the version number

## 0.1.5 - 2026-12-21

- Version bump for OTA verification after v0.1.4 was installed via USB
- No functional changes

## 0.1.4 - 2026-12-21

- Fix GitCode OTA firmware downloads that use chunked transfer encoding
- Add the missing "本" glyph to the font
- Use the GitCode Release with fixed tag `ota` as the OTA source
- Add OTA download diagnostics for HTTP, chunked transfers, and Update failures

## 0.1.3 - 2026-12-21

- Animate the update check with a cycling ellipsis
- Run the update check in a background task so the UI stays responsive
- Prevent deep sleep while an update check or download is active

## 0.1.2 - 2026-12-21

- Switch the OTA source to GitCode
- Add detailed OTA check diagnostics
- Preserve the signed manifest and firmware verification flow

## 0.1.1 - 2026-12-21

- Add signed OTA manifest verification
- Add startup health confirmation and rollback protection
- Add OTA check and update UI
