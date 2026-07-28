# Nexus Mods upload checklist

## Suggested listing

- **Name:** CyberEye2077
- **Version:** 0.5.0
- **Category:** Gameplay
- **Main file:** `CyberEye2077-v0.5.0.zip`
- **Main-file version:** 0.5.0
- **Required mods:** RED4ext 1.30.0 or newer, Cyber Engine Tweaks, and Native Settings UI
- **Required hardware:** Tobii Eye Tracker 5
- **Game version tested:** Cyberpunk 2077 2.31
- **Mod manager:** Vortex supported

## Short description

Native Tobii Eye Tracker 5 gaze and head control for Cyberpunk 2077. Includes
smooth first-person camera movement, F8 toggle, F9 recenter, quickhack/scanner
assistance, and a configurable snap to the tracked view when entering ADS.
Includes an in-game Native Settings UI page with live feature and sensitivity
controls.

## Paste-ready Nexus description

```text
[b]CyberEye2077[/b]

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
[*]In-game Native Settings UI page with live controls and persistent settings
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
[*][url=https://www.nexusmods.com/cyberpunk2077/mods/107]Cyber Engine Tweaks[/url]
[*][url=https://www.nexusmods.com/cyberpunk2077/mods/3518]Native Settings UI[/url]
[/list]

[b]Vortex installation[/b]

[list=1]
[*]Install and calibrate Tobii Experience.
[*]Install RED4ext 1.30.0 or newer.
[*]Install Cyber Engine Tweaks and Native Settings UI.
[*]Install this ZIP through Vortex.
[*]Enable the mod and Deploy Mods.
[*]Fully restart Cyberpunk 2077.
[/list]

[b]Manual installation[/b]

Extract the ZIP directly into the Cyberpunk 2077 game folder. The final path
must be:

[code]
Cyberpunk 2077\red4ext\plugins\CyberEye2077\CyberEye2077.dll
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

If it overshoots, decrease them. In-game Native Settings UI changes apply
immediately; restart after editing the INI manually.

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

## Paste-ready v0.5.0 changelog

```text
- Renamed the mod, plugin, configuration, and documentation to CyberEye2077.
- Added an in-game Native Settings UI with immediate, persistent controls.
- Added precision scanner gaze with dedicated response settings and live
  zoom-based 1x/6x gaze and head sensitivity interpolation.
- Added a 750 ms latched scanner/quickhack gaze hold that retains head movement.
- Added a right-click scanner hold that freezes the complete tracked camera.
- Added extended visual head range independently of optional, smoothed
  head-driven character turning.
- Disabled head-driven mouse input outside active gameplay.
- Added an optional experimental ADS target marker constrained to the game
  window and driven by the configured snap values.
- Corrected the complete gaze/head ADS transfer and set the tested horizontal
  and vertical snap defaults to 2000.
- Corrected gaze response limiting.
- Added neutral camera/input reset and a 500 ms resume delay after Alt-Tab.
- Updated the tested default gaze and head sensitivity values.
```

## Before publishing

1. Upload `CyberEye2077-v0.5.0.zip` as the main file.
2. Add RED4ext, Cyber Engine Tweaks, and Native Settings UI as required Nexus dependencies.
3. State clearly that Tobii Eye Tracker 5 hardware and Tobii Experience are
   required.
4. Add at least one screenshot showing the installed
   `red4ext\plugins\CyberEye2077` folder.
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
