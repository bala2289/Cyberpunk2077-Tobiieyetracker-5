# CyberEye2077 v0.5.1

Changes since v0.5.0:

- Added **CyberEye2077: Hold for ADS tracking**, a customizable CET keyboard
  or mouse binding. When the corresponding Mod Settings option is enabled,
  continuous weapon-ADS tracking stays fixed until this input is held and
  freezes again immediately when released.
- Added **CyberEye2077: Hold for vehicle tracking** as a separate customizable
  CET binding.
- Added **Require hold input for vehicle tracking** to Mod Settings:
  - **On:** vehicle tracking is enabled only while its assigned input is held.
  - **Off:** tracking remains continuously active while driving.
- Both new hold actions are silent, work only during active gameplay, and clear
  safely when focus or the relevant gameplay state is lost.
- Releasing the vehicle tracking input recenters the tracked camera and resets
  the head baseline before the camera is held still.
