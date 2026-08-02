# CyberEye2077 v0.5.0

Changes since v0.4.1:

- Renamed the mod, native plugin, configuration, build output, and documentation
  to **CyberEye2077**.
- Added an in-game **Mods > CyberEye2077** Native Settings UI page. Feature
  toggles and sensitivity, smoothing, scanner, extended-view, and ADS controls
  apply immediately and persist to `CyberEye2077.ini`.
- Added scanner-aware tracking:
  - Scanner right-click is distinguished from weapon ADS.
  - Precision scanner gaze has its own smoothing, deadzone, and response limit.
  - Live scanner zoom automatically interpolates separate 1x/6x gaze and head
    sensitivity values.
  - Detecting a scanner/quickhack target latches gaze for 750 ms through brief
    detection dropouts while head movement remains available.
  - Holding right mouse in scanner mode freezes the complete tracked camera for
    stable reading and quickhack selection.
- Added extended head-view options:
  - Extended visual head range can be used without turning the character.
  - Optional head-driven character/camera turning provides wider DCS-style
    movement with configurable strength and smoothing.
  - Head-driven mouse input is disabled outside active gameplay.
- Added an optional experimental cyan ADS target marker, constrained to the
  active game window and driven by the configured ADS snap values.
- Corrected ADS transfer to preserve the complete pre-ADS gaze/head direction,
  made snap calibration independent of visual gaze sensitivity, and raised the
  tested horizontal/vertical snap defaults to `2000`.
- Corrected gaze filtering so smoothing no longer unintentionally reduces the
  configured per-frame response limit.
- Added focus-loss safety. Alt-Tab stops camera updates, hides the ADS marker,
  clears pending offsets and mouse input, then resumes neutrally after a
  500 ms delay.
- Promoted the tested sensitivity defaults:
  - Gaze horizontal/vertical: `0.12` / `0.17`
  - Head horizontal/vertical: `0.55` / `0.50`
