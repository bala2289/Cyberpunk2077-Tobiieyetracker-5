# CyberEye2077

Native gaze- and head-assisted first-person camera control for Cyberpunk 2077
using the Tobii Eye Tracker 5.

Current release: **v0.5.1**

## What it does

- Moves the on-foot first-person camera with Tobii eye gaze and head rotation.
- Provides precision scanner tracking with separate gaze response controls.
- Reads the live scanner zoom and interpolates configurable gaze/head
  sensitivity between the 1x and 6x endpoints.
- Latches gaze on a detected scanner or quickhack target for 750 ms through
  brief detection dropouts. Head movement remains active during this lock.
- Freezes the complete tracked scanner camera while right mouse is held, making
  the quickhack list easier to read and select.
- Provides an extended visual head view without turning the character.
- Optionally converts head movement into smoothed game-camera/character turning
  for a wider DCS-style range.
- Snaps weapon aim once toward the tracked view when entering ADS, then returns
  control to normal mouse aim.
- Optionally displays an experimental cyan preview marker for the prepared ADS
  snap direction.
- Stops camera and head-driven mouse updates outside active gameplay. Alt-Tab
  clears pending offsets and resumes neutrally after 500 ms.
- Adds a native-style **Mods > CyberEye2077** page with live, persistent
  controls for features, sensitivity, response, scanner behavior, and ADS.
- Supports `F8` tracking toggle, `F9` head recentering, and an experimental
  `Left Alt` gaze cursor for compatible menus. During continuous weapon ADS,
  the camera stays fixed until a customizable CET tracking input is held.
- Offers a separate customizable hold input for vehicles: the camera remains
  fixed while driving unless that input is held.
- Runs as a native RED4ext plugin; no separate EXE or console is required.

This is gaze/head-assisted camera control, not automatic enemy detection,
aimbotting, aim lock, or automatic firing.

## Requirements

- Cyberpunk 2077 for Windows.
- Tobii Eye Tracker 5.
- Tobii Experience installed, with the tracker calibrated and working.
- RED4ext 1.30.0 or newer.
- Cyber Engine Tweaks.
- Native Settings UI.

Useful links:

- [Tobii software and drivers](https://gaming.tobii.com/getstarted/)
- [RED4ext on Nexus Mods](https://www.nexusmods.com/cyberpunk2077/mods/2380)
- [Cyber Engine Tweaks on Nexus Mods](https://www.nexusmods.com/cyberpunk2077/mods/107)
- [Native Settings UI on Nexus Mods](https://www.nexusmods.com/cyberpunk2077/mods/3518)

## Install with Vortex

1. Install and calibrate Tobii Experience.
2. Install RED4ext 1.30.0 or newer through Vortex.
3. Install Cyber Engine Tweaks and Native Settings UI through Vortex.
4. Download `CyberEye2077-v0.5.1.zip`.
5. Open Vortex and select Cyberpunk 2077.
6. Drag the ZIP into the **Mods** page, or use **Install From File**.
7. Enable the mod and click **Deploy Mods**.
8. Fully close and restart Cyberpunk 2077.

When updating, let v0.5.1 replace the older CyberEye2077 version. Do not
leave two versions enabled.

## Manual install

1. Fully close Cyberpunk 2077.
2. Open the Cyberpunk 2077 installation folder. In Steam, this is available
   through **Properties > Installed Files > Browse**.
3. Extract the contents of `CyberEye2077-v0.5.1.zip` directly into
   that folder.
4. Allow files from an older version to be replaced.
5. Start the game normally.

After installation, the layout should be:

```text
Cyberpunk 2077\
  bin\
  red4ext\
    plugins\
      CyberEye2077\
        CyberEye2077.dll
        CyberEye2077.ini
        tobii_stream_engine.dll
  bin\
    x64\
      plugins\
        cyber_engine_tweaks\
          mods\
            CyberEye2077\
              init.lua
```

Do not extract the ZIP into `bin\x64`, and do not run
`CyberEye2077.dll` directly.

## First-time setup and use

1. Open Tobii Experience and verify that both gaze and head tracking respond.
2. Start Cyberpunk 2077.
3. Load a save and test while on foot in first person.
4. Look away from the screen center: the camera should follow smoothly.
5. Turn your head left, right, up, and down to test head tracking.
6. Face forward comfortably and press `F9` to set that position as center.
7. Press `F8` to toggle tracking off or on. A Windows beep confirms the change.
8. Look toward a point and press right mouse to enter ADS. The aim should snap
   once toward the tracked location, after which the mouse controls ADS
   normally.

Open **Mods > CyberEye2077** from the main
or pause menu to enable
or disable features and tune sensitivity. Select **Apply** to update the
tracker immediately. Applied values are also saved to `CyberEye2077.ini`.

Manual INI edits are loaded at game startup, so restart the game after editing
the file outside the game.

## Controls

| Key | Action |
| --- | --- |
| `F8` | Toggle gaze and head tracking |
| `F9` | Recenter head tracking |
| Customizable CET binding | Hold to temporarily enable tracking during weapon ADS; releasing it holds the camera still |
| Customizable vehicle binding | Hold to temporarily enable tracking in a vehicle; releasing it recenters and holds the camera still |
| Right mouse | Enter ADS and snap once to the tracked view |
| Hold `Left Alt` | Experimental gaze cursor for compatible menus |

## Configuration

The recommended way to configure the mod is the in-game
**Mods > CyberEye2077** page. It includes:

- Master, gaze, head, continuous weapon-ADS tracking, ADS snap, experimental
  target-dot, and Alt gaze-cursor switches.
- Precision scanner gaze and quickhack gaze-lock controls.
- Scanner right-click complete-camera hold.
- Independent extended visual head view and optional character-turning mode.
- Horizontal and vertical gaze/head sensitivity.
- Live scanner sensitivity endpoints for gaze and head at 1x and 6x zoom.
- Zoom/ADS and legacy scanner multipliers.
- Gaze deadzone, smoothing, response limits, camera smoothing, extended-head
  smoothing, mouse-transfer calibration, and ADS snap strength.

The settings page reads existing INI values when it starts and writes applied
changes back to the same file.

Edit this file while the game is closed:

```text
Cyberpunk 2077\red4ext\plugins\CyberEye2077\CyberEye2077.ini
```

Default v0.5.1 configuration:

```ini
[Tracking]
Enabled=1
ToggleEnabled=1
ToggleVirtualKey=119
ToggleBeep=1
TrackingWhileAiming=0
ADSHoldToggleEnabled=1
VehicleHoldInputEnabled=1
SnapOnADS=1
SnapYawCountsPerRadian=2000
SnapPitchCountsPerRadian=2000
GazeEnabled=1
HeadEnabled=1
QuickhackListGazeGuard=1
HoldScannerCameraOnRightClick=1
ExtendedHeadRotation=0
PrecisionScanGaze=1
ExtendedVisualHeadView=1
ADSTargetDot=0
GazeYawRadians=0.12
GazePitchRadians=-0.17
HeadYawScale=-0.55
HeadPitchScale=0.50
ZoomSensitivityScale=0.60
ScanSensitivityScale=0.60
QuickhackListBoundary=0.32
ExtendedHeadYawScale=3.00
ExtendedHeadPitchScale=2.00
HeadMouseCountsPerRadian=575
ExtendedHeadSmoothing=0.92
ScanGazeSmoothing=0.82
ScanDeadzone=0.03
ScanMaxGazeStepPerFrame=0.040
ScanGazeSensitivity1x=1.00
ScanGazeSensitivity6x=0.28
ScanHeadSensitivity1x=1.00
ScanHeadSensitivity6x=0.38
Deadzone=0.08
GazeSmoothing=0.90
CameraSmoothing=0.88
MaxGazeStepPerFrame=0.022
MaxYawRadians=0.77
MaxPitchRadians=0.28
WheelGazeCursor=1
```

Important settings:

| Setting | Effect |
| --- | --- |
| `Enabled` | Initial tracking state when the game starts |
| `ToggleVirtualKey` | Windows virtual-key code used for the toggle; `119` is `F8` |
| `TrackingWhileAiming` | Continuous visual tracking during ADS; keep at `0` to avoid weapon/camera misalignment |
| `ADSHoldToggleEnabled` | Keeps the ADS camera fixed by default and enables tracking only while the customizable CET input is held |
| `VehicleHoldInputEnabled` | `1`: track only while the customizable vehicle input is held. `0`: keep tracking continuously active while driving |
| `SnapOnADS` | Enables the one-time tracked-view snap when ADS begins |
| `SnapYawCountsPerRadian` | Horizontal ADS snap strength for the complete gaze/head visual direction |
| `SnapPitchCountsPerRadian` | Vertical ADS snap strength for the complete gaze/head visual direction |
| `GazeYawRadians` | Horizontal gaze sensitivity |
| `GazePitchRadians` | Vertical gaze sensitivity; negative keeps vertical direction correct |
| `HeadYawScale` | Horizontal head sensitivity; negative keeps left/right direction correct |
| `HeadPitchScale` | Vertical head sensitivity |
| `ZoomSensitivityScale` | Gaze/head sensitivity multiplier during right-click zoom/ADS |
| `ScanSensitivityScale` | Legacy scanner multiplier used when precision scanner gaze is disabled; head tracking uses the live zoom endpoints |
| `QuickhackListGazeGuard` | Latches and freezes gaze while targeting or reading the quickhack list; head tracking remains active |
| `QuickhackListBoundary` | Left-side fallback boundary used by the quickhack gaze guard when target detection is unavailable |
| `HoldScannerCameraOnRightClick` | Freezes the scanner camera at its current position while right mouse is held |
| `ExtendedHeadRotation` | **Head movement turns character** in Mod Settings; maps head changes to the actual game camera for a wider DCS-style view |
| `PrecisionScanGaze` | Uses scan-specific low-deadzone, faster-response gaze processing |
| `ExtendedVisualHeadView` | Expands visual-only head-camera travel without turning the character |
| `ADSTargetDot` | Shows an experimental cyan marker for the filtered direction prepared for ADS snap |
| `ExtendedHeadYawScale` | Horizontal amplification for extended head rotation |
| `ExtendedHeadPitchScale` | Vertical amplification for extended head rotation |
| `HeadMouseCountsPerRadian` | Continuous character-turning calibration; ADS snap uses the separate horizontal/vertical snap strengths |
| `ExtendedHeadSmoothing` | Higher values reduce jitter in character-turning head movement, with some added response delay |
| `ScanGazeSmoothing` | Scanner-only gaze smoothing when precision scan mode is enabled |
| `ScanDeadzone` | Scanner-only gaze deadzone when precision scan mode is enabled |
| `ScanMaxGazeStepPerFrame` | Scanner-only response/travel limiter per frame |
| `ScanGazeSensitivity1x` / `ScanGazeSensitivity6x` | Gaze sensitivity endpoints interpolated across the live 1x–6x scanner zoom range |
| `ScanHeadSensitivity1x` / `ScanHeadSensitivity6x` | Head sensitivity endpoints interpolated across the live 1x–6x scanner zoom range |
| `Deadzone` | Ignores small gaze movements around screen center |
| `GazeSmoothing` | Higher values make gaze smoother but more delayed |
| `CameraSmoothing` | Higher values smooth the combined camera movement |
| `MaxYawRadians` | Maximum horizontal tracked-camera travel |
| `MaxPitchRadians` | Maximum vertical tracked-camera travel |

### Quick tuning

- Gaze is too strong: lower `GazeYawRadians` and `GazePitchRadians` by the same
  percentage. Keep the pitch value negative.
- Gaze is too weak: increase those two values by the same percentage.
- Gaze jitters: slightly increase `Deadzone`, `GazeSmoothing`, or
  `CameraSmoothing`.
- Gaze feels delayed: slightly lower `GazeSmoothing`.
- Head movement is too strong or weak: adjust `HeadYawScale` and
  `HeadPitchScale`. Keep yaw negative.
- Wide head movement is jittery: increase `ExtendedHeadSmoothing`. Lower it if
  character turning feels delayed.
- Disable **Head movement turns character** to keep visual-only head tracking
  without changing the character's facing direction.
- Keep **Extended visual head view** enabled for wider visual head movement even
  when character turning is disabled.
- If precision scanner gaze feels noisy, raise its deadzone or smoothing. If it
  feels delayed, lower scanner smoothing.
- Scanner gaze latches on the detected look-at target while the quickhack list
  is being read; head tracking remains active.
- Head-driven mouse movement is automatically disabled outside active gameplay,
  including the main menu, loading screens, and paused states.
- ADS snap stops short: increase both `Snap*CountsPerRadian` values.
- ADS snap overshoots: decrease both `Snap*CountsPerRadian` values.
- Horizontal and vertical ADS snap differ: tune the two snap values separately.
- The tested v0.5.1 ADS snap default is `2000` for both axes. The in-game
  controls support values up to `6000` for other mouse/game sensitivities.
- Camera moves while reading quickhacks: increase `QuickhackListBoundary`.
- Quickhack guard activates too far from the list: decrease
  `QuickhackListBoundary`.
- Extended head rotation is too weak: increase its horizontal/vertical scale
  or `HeadMouseCountsPerRadian`.
- Extended head rotation is too strong: reduce the scale values first.

Change values in small increments and test again. Native Settings UI changes
apply live; only direct INI edits require restarting the game.

## Checking whether it loaded

RED4ext loads the plugin inside the game, and Native Settings UI provides its
configuration page.

1. Start the game and load a save.
2. Press `F8` and listen for the toggle beep.
3. Check the newest file in:

```text
Cyberpunk 2077\red4ext\logs\
```

Search for `CyberEye2077` or `Tobii Eye Tracker connected`. If there is no
plugin entry, verify the installation path and RED4ext version.

## Troubleshooting

### Nothing moves

- Confirm Tobii Experience can see gaze and head movement before opening the
  game.
- Press `F8` once in case tracking started disabled.
- Make sure the mod is under
  `red4ext\plugins\CyberEye2077`, not under `bin\x64`.
- In Vortex, enable both RED4ext and this mod, then deploy.
- Confirm only one CyberEye2077 version is enabled.
- Fully restart the game after changing files or settings.

### Gaze works but head tracking does not

- Verify head tracking works in Tobii Experience.
- Confirm `HeadEnabled=1`.
- Face forward and press `F9`.

### Tracking direction is wrong

Restore the v0.5.1 defaults:

```ini
GazePitchRadians=-0.17
HeadYawScale=-0.55
HeadPitchScale=0.50
```

### ADS snap is inaccurate

Cyberpunk's mouse sensitivity affects the snap distance. Tune
`SnapYawCountsPerRadian` and `SnapPitchCountsPerRadian`. Test with a stationary
object before using it in combat.

### Vortex restores old settings

Editing the deployed INI changes only the current deployed copy. A later
Vortex redeploy can restore the INI from its staging folder. Either edit the
mod's INI through Vortex or install v0.5.1 again and then deploy.

## Current limitations

- First-person, on-foot camera only.
- Third-person vehicle camera tracking is not implemented.
- Continuous gaze/head camera tracking is disabled during ADS by default.
- ADS snap depends on the game's mouse sensitivity and may need calibration.
- Weapon-wheel gaze selection is experimental and may not work in every menu.
- Tobii Eye Tracker 5 is supported; a normal webcam is not.
- Changes to the INI require a complete game restart.

## Uninstall

In Vortex, disable or remove **CyberEye2077** and deploy again.

For a manual installation, remove only:

```text
Cyberpunk 2077\red4ext\plugins\CyberEye2077\
Cyberpunk 2077\bin\x64\plugins\cyber_engine_tweaks\mods\CyberEye2077\
```

Do not remove RED4ext if other installed mods require it.

## Version history

### v0.5.1

See [CHANGELOG_v0.5.1.md](CHANGELOG_v0.5.1.md) for the customizable ADS and
vehicle tracking controls added since v0.5.0.

### v0.5.0

See [CHANGELOG_v0.5.0.md](CHANGELOG_v0.5.0.md) for the final changes from
v0.4.1 to v0.5.0. Superseded TEST builds and abandoned intermediate behavior
are intentionally omitted.

## Credits and licensing

Based on Jay-D's MIT-licensed
[RED4ext-CyberEyeTracking](https://github.com/Jdiablo/RED4ext-CyberEyeTracking)
and built with the RED4ext SDK.

See `LICENSE.md` for the source-code license. Tobii's runtime and SDK remain
subject to Tobii's terms. Confirm that redistribution of the bundled Tobii
runtime is permitted for your Nexus release; if not, remove it from the
archive and require users to obtain the runtime through Tobii Experience.

Cyberpunk 2077 is owned by CD PROJEKT S.A. Tobii and Eye Tracker 5 are Tobii AB
products. This project is unofficial and unaffiliated with either company.
