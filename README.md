# Cyberpunk Tobii Native

Native gaze- and head-assisted first-person camera control for Cyberpunk 2077
using the Tobii Eye Tracker 5.

Current release: **v0.4.1**

## What it does

- Moves the first-person camera using both eye gaze and head rotation.
- Works while exploring, scanning, and selecting quickhack targets in the world.
- Snaps weapon aim once toward the tracked view when entering ADS, then returns
  control to the normal mouse aim.
- Press `F8` to enable or disable all tracking at any time.
- Press `F9` to recenter head tracking.
- Hold `Left Alt` to place the Windows cursor at the gaze point for compatible
  menus. Weapon-wheel selection is experimental.
- Provides configurable sensitivity, smoothing, deadzone, travel limits, and
  ADS snap strength.
- Runs as a native RED4ext plugin. No separate EXE or console window is needed.

This is gaze/head-assisted camera control, not automatic enemy detection,
aimbotting, aim lock, or automatic firing.

## Requirements

- Cyberpunk 2077 for Windows.
- Tobii Eye Tracker 5.
- Tobii Experience installed, with the tracker calibrated and working.
- RED4ext 1.30.0 or newer.

Useful links:

- [Tobii software and drivers](https://gaming.tobii.com/getstarted/)
- [RED4ext on Nexus Mods](https://www.nexusmods.com/cyberpunk2077/mods/2380)

## Install with Vortex

1. Install and calibrate Tobii Experience.
2. Install RED4ext 1.30.0 or newer through Vortex.
3. Download `CyberpunkTobii-Native-v0.4.1.zip`.
4. Open Vortex and select Cyberpunk 2077.
5. Drag the ZIP into the **Mods** page, or use **Install From File**.
6. Enable the mod and click **Deploy Mods**.
7. Fully close and restart Cyberpunk 2077.

When updating, let v0.4.1 replace the older Cyberpunk Tobii version. Do not
leave two versions enabled.

## Manual install

1. Fully close Cyberpunk 2077.
2. Open the Cyberpunk 2077 installation folder. In Steam, this is available
   through **Properties > Installed Files > Browse**.
3. Extract the contents of `CyberpunkTobii-Native-v0.4.1.zip` directly into
   that folder.
4. Allow files from an older version to be replaced.
5. Start the game normally.

After installation, the layout should be:

```text
Cyberpunk 2077\
  bin\
  red4ext\
    plugins\
      CyberpunkTobii\
        CyberpunkTobii.dll
        CyberpunkTobii.ini
        tobii_stream_engine.dll
```

Do not extract the ZIP into `bin\x64`, and do not run
`CyberpunkTobii.dll` directly.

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

The plugin loads its configuration only at game startup. Fully restart the
game after changing the INI.

## Controls

| Key | Action |
| --- | --- |
| `F8` | Toggle gaze and head tracking |
| `F9` | Recenter head tracking |
| Right mouse | Enter ADS and snap once to the tracked view |
| Hold `Left Alt` | Experimental gaze cursor for compatible menus |

## Configuration

Edit this file while the game is closed:

```text
Cyberpunk 2077\red4ext\plugins\CyberpunkTobii\CyberpunkTobii.ini
```

Default v0.4.1 configuration:

```ini
[Tracking]
Enabled=1
ToggleEnabled=1
ToggleVirtualKey=119
ToggleBeep=1
TrackingWhileAiming=0
SnapOnADS=1
SnapYawCountsPerRadian=575
SnapPitchCountsPerRadian=575
GazeEnabled=1
HeadEnabled=1
GazeYawRadians=0.36
GazePitchRadians=-0.24
HeadYawScale=-1.10
HeadPitchScale=1.25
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
| `SnapOnADS` | Enables the one-time tracked-view snap when ADS begins |
| `SnapYawCountsPerRadian` | Horizontal ADS snap strength |
| `SnapPitchCountsPerRadian` | Vertical ADS snap strength |
| `GazeYawRadians` | Horizontal gaze sensitivity |
| `GazePitchRadians` | Vertical gaze sensitivity; negative keeps vertical direction correct |
| `HeadYawScale` | Horizontal head sensitivity; negative keeps left/right direction correct |
| `HeadPitchScale` | Vertical head sensitivity |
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
- ADS snap stops short: increase both `Snap*CountsPerRadian` values.
- ADS snap overshoots: decrease both `Snap*CountsPerRadian` values.
- Horizontal and vertical ADS snap differ: tune the two snap values separately.

Change values in small increments, restart the game, and test again.

## Checking whether it loaded

There is no separate mod window. RED4ext loads the plugin inside the game.

1. Start the game and load a save.
2. Press `F8` and listen for the toggle beep.
3. Check the newest file in:

```text
Cyberpunk 2077\red4ext\logs\
```

Search for `Cyberpunk Tobii` or `Tobii Eye Tracker connected`. If there is no
plugin entry, verify the installation path and RED4ext version.

## Troubleshooting

### Nothing moves

- Confirm Tobii Experience can see gaze and head movement before opening the
  game.
- Press `F8` once in case tracking started disabled.
- Make sure the mod is under
  `red4ext\plugins\CyberpunkTobii`, not under `bin\x64`.
- In Vortex, enable both RED4ext and this mod, then deploy.
- Confirm only one Cyberpunk Tobii version is enabled.
- Fully restart the game after changing files or settings.

### Gaze works but head tracking does not

- Verify head tracking works in Tobii Experience.
- Confirm `HeadEnabled=1`.
- Face forward and press `F9`.

### Tracking direction is wrong

Restore the v0.4.1 defaults:

```ini
GazePitchRadians=-0.24
HeadYawScale=-1.10
HeadPitchScale=1.25
```

### ADS snap is inaccurate

Cyberpunk's mouse sensitivity affects the snap distance. Tune
`SnapYawCountsPerRadian` and `SnapPitchCountsPerRadian`. Test with a stationary
object before using it in combat.

### Vortex restores old settings

Editing the deployed INI changes only the current deployed copy. A later
Vortex redeploy can restore the INI from its staging folder. Either edit the
mod's INI through Vortex or install v0.4.1 again and then deploy.

## Current limitations

- First-person, on-foot camera only.
- Third-person vehicle camera tracking is not implemented.
- Continuous gaze/head camera tracking is disabled during ADS by default.
- ADS snap depends on the game's mouse sensitivity and may need calibration.
- Weapon-wheel gaze selection is experimental and may not work in every menu.
- Tobii Eye Tracker 5 is supported; a normal webcam is not.
- Changes to the INI require a complete game restart.

## Uninstall

In Vortex, disable or remove **Cyberpunk Tobii Native** and deploy again.

For a manual installation, remove only:

```text
Cyberpunk 2077\red4ext\plugins\CyberpunkTobii\
```

Do not remove RED4ext if other installed mods require it.

## Version history

### v0.4.1

- Reduced horizontal and vertical gaze sensitivity by 20%.
- Default gaze sensitivity is now `0.36` yaw and `-0.24` pitch.

### v0.4.0

- Added configurable one-time aim snap when entering ADS.
- Added separate horizontal and vertical snap calibration.

### v0.3.5

- Increased horizontal head-tracking range by approximately 20 degrees on
  either side.
- Smoothed eye tracking.

### v0.3.4

- Corrected inverted vertical eye tracking.

### v0.3.3

- Corrected reversed horizontal head movement.
- Increased vertical head movement and reduced gaze delay.

### v0.3.2

- Disabled continuous tracked-camera offsets during ADS by default to prevent
  camera/crosshair mismatch.

### v0.3.1

- Added the `F8` tracking toggle.

### v0.3.0

- Added fixation smoothing, stronger head tracking, `F9` recentering, and the
  experimental gaze cursor.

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
