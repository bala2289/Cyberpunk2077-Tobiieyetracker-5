# Nexus Mods upload checklist

## Suggested listing

- **Name:** Cyberpunk Tobii Native - Eye and Head Tracking
- **Version:** 0.4.1
- **Category:** Gameplay
- **Main file:** `CyberpunkTobii-Native-v0.4.1.zip`
- **Main-file version:** 0.4.1
- **Required mod:** RED4ext 1.30.0 or newer
- **Required hardware:** Tobii Eye Tracker 5
- **Game version tested:** Cyberpunk 2077 2.31
- **Mod manager:** Vortex supported

## Short description

Native Tobii Eye Tracker 5 gaze and head control for Cyberpunk 2077. Includes
smooth first-person camera movement, F8 toggle, F9 recenter, quickhack/scanner
assistance, and a configurable snap to the tracked view when entering ADS.

## Paste-ready Nexus description

```text
[b]Cyberpunk Tobii Native[/b]

Adds native gaze- and head-assisted first-person camera control to Cyberpunk
2077 using the Tobii Eye Tracker 5.

[b]Features[/b]

[list]
[*]Smooth gaze steering for exploration, scanning, and world quickhack targets
[*]Head rotation blended with eye tracking
[*]One-time snap toward the tracked view when entering ADS
[*]F8 toggle with confirmation beep
[*]F9 head-tracking recenter
[*]Configurable sensitivity, smoothing, deadzone, range, and ADS snap strength
[*]Native RED4ext plugin; no separate EXE or console window
[/list]

This is assisted camera control. It does not detect enemies, lock aim, fire
weapons, or provide multiplayer automation.

[b]Requirements[/b]

[list]
[*]Cyberpunk 2077 for Windows
[*]Tobii Eye Tracker 5
[*]Tobii Experience installed and calibrated
[*][url=https://www.nexusmods.com/cyberpunk2077/mods/2380]RED4ext 1.30.0 or newer[/url]
[/list]

[b]Vortex installation[/b]

[list=1]
[*]Install and calibrate Tobii Experience.
[*]Install RED4ext 1.30.0 or newer.
[*]Install this ZIP through Vortex.
[*]Enable the mod and Deploy Mods.
[*]Fully restart Cyberpunk 2077.
[/list]

[b]Manual installation[/b]

Extract the ZIP directly into the Cyberpunk 2077 game folder. The final path
must be:

[code]
Cyberpunk 2077\red4ext\plugins\CyberpunkTobii\CyberpunkTobii.dll
[/code]

[b]Controls[/b]

[list]
[*]F8: toggle gaze and head tracking
[*]F9: recenter head tracking
[*]Right mouse: enter ADS and snap once toward the tracked view
[*]Hold Left Alt: experimental gaze cursor for compatible menus
[/list]

[b]ADS snap calibration[/b]

If ADS snap stops short, increase:

[code]
SnapYawCountsPerRadian=575
SnapPitchCountsPerRadian=575
[/code]

If it overshoots, decrease them. The game must be fully restarted after INI
changes.

[b]Important limitations[/b]

[list]
[*]First-person on-foot camera only
[*]Third-person vehicle camera tracking is not implemented
[*]Weapon-wheel gaze selection is experimental
[*]A normal webcam is not supported
[*]ADS snap may need calibration for your mouse sensitivity
[/list]

See the README included in the download for the complete configuration guide
and troubleshooting steps.

[b]Credits[/b]

Based on Jay-D's MIT-licensed RED4ext-CyberEyeTracking project and built using
the RED4ext SDK.

Cyberpunk 2077 is owned by CD PROJEKT S.A. Tobii and Eye Tracker 5 are Tobii AB
products. This project is unofficial and unaffiliated with either company.
```

## Paste-ready v0.4.1 changelog

```text
- Reduced horizontal and vertical eye-tracking sensitivity by 20%.
- Added one-time aim snap to the tracked view when entering ADS.
- Added separate horizontal and vertical ADS snap calibration.
- Added F8 enable/disable toggle and F9 head recenter.
- Corrected horizontal head direction and vertical gaze direction.
- Increased head-tracking range and improved gaze smoothing.
- Disabled continuous tracked-camera offset during ADS by default to keep
  weapon aim aligned.
```

## Before publishing

1. Upload `CyberpunkTobii-Native-v0.4.1.zip` as the main file.
2. Add RED4ext as a required Nexus dependency.
3. State clearly that Tobii Eye Tracker 5 hardware and Tobii Experience are
   required.
4. Add at least one screenshot showing the installed
   `red4ext\plugins\CyberpunkTobii` folder.
5. Add a screenshot or short video demonstrating gaze/head camera movement,
   `F8`, `F9`, and ADS snap.
6. Confirm the Nexus permissions selections match the MIT license and the
   licenses of all bundled third-party binaries.
7. Confirm Tobii permits redistribution of `tobii_stream_engine.dll`. If it
   does not, remove that DLL before uploading and update the requirements.
8. Test the exact uploaded archive with a clean Vortex installation.

## Recommended permissions

The original source is MIT-licensed, so source modifications and redistribution
are allowed when the copyright and license notice remain included. Do not grant
permissions for third-party components beyond the rights their owners provide.
Review the Nexus permissions form carefully, especially asset reuse, conversion,
and commercial-use fields.
