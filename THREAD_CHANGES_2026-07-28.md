# CyberEye2077 — Thread Changes

Date: 2026-07-28
Scope: Changes completed in this chat thread after resuming work on gaze sensitivity and scanner quickhack behavior.

## TEST14 — Gaze range and response

- Corrected the gaze response calculation in `native/src/Main.cpp`.
- Previously, the per-frame gaze movement was limited first and then multiplied
  by the smoothing blend. At the default smoothing value this reduced the
  effective response limit to approximately 10% of its configured value.
- Gaze smoothing is now applied to the raw displacement before the configured
  response limit is enforced.
- Increased the temporary TEST14 defaults to:
  - Horizontal gaze: `0.80`
  - Vertical gaze: `0.50`
- Updated the Native Settings defaults and packaged configuration accordingly.
- Built successfully with zero warnings and zero errors.

Artifact:

`dist-native/CyberEye2077-v0.5.0-TEST14.zip`

SHA-256:

`53ABE1F9A3F273F621726F09E362D2FAC4A2E40AF2C0B69B7EFABC82A8FCE80A`

## TEST15 — Quickhack camera hold

- Added a latched scanner/quickhack hold.
- Added a 750 ms grace period so brief `TargetingSystem` detection dropouts do
  not repeatedly release and reacquire the hold.
- TEST15 froze both gaze and head-camera movement while targeting or reading the
  quickhack list.
- Updated the INI comments, Native Settings description, README, and Nexus
  changelog.
- Built successfully with zero warnings and zero errors.

Artifact:

`dist-native/CyberEye2077-v0.5.0-TEST15.zip`

SHA-256:

`34A6B95943EB28DB19B1241710C679B46D1A53123097999DD71B7302C3819525`

## TEST16 — Gaze-only quickhack lock and Alt-Tab reset

- Changed automatic scanner/quickhack locking to freeze only gaze.
- Head tracking remains active while a target is held or the quickhack list is
  being read.
- Retained the 750 ms gaze-lock grace period to handle target-detection flicker.
- The explicit right-mouse scanner hold still freezes the complete tracked
  camera.
- Located the live settings persisted by the installed game copy and promoted
  the current sensitivity values to the shipped defaults:
  - Horizontal gaze: `0.12`
  - Vertical gaze: `0.17`
  - Horizontal head: `0.55`
  - Vertical head: `0.50`
- Added foreground-window detection.
- While the game is unfocused:
  - Camera updates stop.
  - ADS target marker is hidden.
  - Filtered gaze and camera offsets are discarded.
  - Head center and head-to-mouse state are reset.
  - Fractional mouse movement and ADS transition state are cleared.
- When focus returns:
  - The camera resumes from zero yaw and pitch.
  - Gaze filtering and head centering restart from fresh samples.
  - Tracking stays neutral for 500 ms before resuming.
- Updated the INI, Native Settings descriptions, README, and Nexus changelog.
- Built successfully with zero warnings and zero errors.

Artifact:

`dist-native/CyberEye2077-v0.5.0-TEST16.zip`

SHA-256:

`A0EC684E036A6C59230C2EECF19B66E55AA4A5EEFBA314A73784F236D5302674`

## Files changed in this thread

- `native/src/Main.cpp`
- `native/config/CyberEye2077.ini`
- `bin/x64/plugins/cyber_engine_tweaks/mods/CyberEye2077/init.lua`
- `README.md`
- `NEXUS_UPLOAD.md`

## Current test candidate

TEST16 is the latest package from this thread. It supersedes TEST14 and TEST15
for testing.
