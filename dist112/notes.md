**Gentle now supports Tequila Classic alongside Native.** One download, one plugin, two install locations.

Gentle brings analogue walking, driving and steering to mouse and keyboard in GTA VI, with extra controls for cycling, kayaking, pool and more.

## What’s changed

- Classic waits for gameplay input before starting the HUD and input hooks.
- Live gauges keep the same layout on both runners. If the game font is unavailable, Gentle uses the VISE font. Lettering may differ, but the bars can display independently of the font.
- Closing the control panel now releases the camera independently of the mouse button guard.
- Gentle only writes setup failures to the VISE log.

## Installation

For Windows x64, GTA VI build **1.0.2.1**, offline single-player only. Install [VISE](https://github.com/letilav0/VISE/releases/latest) with hook support first. Classic was tested with VISE 1.2.5.

1. Close the game and extract [Gentle-1.1.2-rc1.zip](https://github.com/dfndmods/gentle/releases/download/v1.1.2-rc1/Gentle-1.1.2-rc1.zip).
2. **New install?** Copy `Gentle.asi` and `Gentle.ini` from the ZIP’s `plugins` folder directly into the folder below for your runner. **Updating?** Replace only `Gentle.asi` to keep your settings. Remove any old GentleKeys, PressureKeys or AnalogueKeys plugins.
3. **On Classic**, leave movement keys released while loading. Once in gameplay, tap **W**, wait at least three seconds, then scroll.

| Runner | Install folder |
| --- | --- |
| Tequila Classic | `Tequila/plugins/` |
| Tequila Native | `Tequila/native/plugins/` |

**Ctrl + Shift + M** opens settings. **Z** toggles shared assists, **/** toggles steering and **Ctrl + Shift + G** toggles Gentle entirely.

## RC1 testing

You may notice a brief hitch on first activation or camera movement behind the open panel on Classic. Native regression testing is still pending. If you encounter a startup or camera issue, please include your runner and VISE versions in the report.

[Full controls](https://github.com/dfndmods/gentle/blob/v1.1.2-rc1/GUIDE.txt) · [All features](https://github.com/dfndmods/gentle/blob/v1.1.2-rc1/README.md) · [Report a bug](https://github.com/dfndmods/gentle/issues) · [Latest stable release](https://github.com/dfndmods/gentle/releases/latest)