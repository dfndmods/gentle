# Gentle

**An immersive M/KB mod for GTA VI** · v1.1.2-rc1 · by DFND

Walk with the crowd, cruise through traffic or pull up and lean against your car. Gentle brings analogue control to M/KB and fixes some awkward minigame controls along the way.

[Download Gentle](https://github.com/dfndmods/gentle/releases/latest) · [Full controls](GUIDE.txt) · [Build from source](BUILD.md)

## Tired of driving everywhere at full speed? Dynamic driving is here.

- **Scroll down** to cruise. **Scroll up** to accelerate.
- **Hold Shift** for full throttle and braking. Release to return to your previous setting.
- **Middle-click** to reset. Prefer full brakes all the time? Set both ends of the braking slider to 100%.
- Tap **/** for gentle steering. Tap **A** or **D** for small corrections, hold for full lock. Adjust with **comma** and **period**.
- **Tap Q** to indicate left or **E** for right. Tap again to cancel. Hold **E** and press **Q** to swap characters.
- Press **Backslash** to taunt while driving.
- **Hold Left Arrow** to open the radio, then **scroll** or press **↑ / ↓** for vehicle controls.

## Gentle Sail and Gentle Flight

- Hold **Space** with A/D on a powered boat for a hard turn, also while holding Shift.
- Boats and aircraft switch profiles automatically. Choose **Land**, **Water** or **Air** under **Vehicles** or **Steer** to tune each separately.
- New installs start at 100% walking and driving pressure. **Middle-click** resets to 40% on foot or 50% in a vehicle. Change these reset values under **Move** and **Vehicles**.
- Steering remembers its toggle. Select **Move → Assists at launch → Resume previous state** to remember **Z** too.

## On foot

- **Scroll** to set Walk (1–100%). **Shift + scroll** or **Move > Sprint pace** adjusts Sprint. Walk is pink and Sprint is mint green. The white marker separates fast walking (1–75%) from running (76–100%). **Shift + middle-click** restores full sprint. **Middle-click** restores the default.
- **Hold Ctrl** while standing still to rest. Try a wall, a parked car, a railing or a ledge.
- **Tap Ctrl** to shuffle poses. Use **WASD** to get going again.

## Cycling works normally now

- **Hold W** to pedal. **W + Shift** to sprint. **Scroll** to change your effort.
- On a bike, **Space** jumps and **Ctrl** brakes.
- **Gentle Kayak** · **W** paddles, **S** reverses and **A/D** steers. **Scroll** for Slow, Normal, Fast or Fastest. **Shift + W** temporarily selects Fastest. **Ctrl + A/D** strafes. **Space** slows the kayak while moving forward.
- Underwater, **hold Shift** to swim forward. **Q** dives and **Space** surfaces.

## Pool is now playable

- **Tap P** once at the table. **Hold right-click** to aim with the mouse. Release to walk around.
- **Scroll** to adjust aim speed. **Hold F** while aiming and move the mouse to add spin.
- When *Move Cue Ball* appears, **tap Shift** once, then use **WASD** to position the ball.
- **Tap P** when you leave. For golf, start with **Shift + P** outside a pool session.

## A lighter touch

- **Gym** · Hold **both mouse buttons** to lift. **Scroll** to set the release speed, then let go to lower the weight. Lower percentages give a slower release.
- **Angle grinder** · **Hold Z** and **scroll** to control pressure.
- **Dual triggers** · Hold **Z** for RT, **X** for LT or both together. **Middle-click** swaps which trigger the wheel adjusts.

## Install

First public release candidate for Windows x64 offline single-player. Requires VISE with hook support and game build **1.0.2.1**. Classic tested with VISE 1.2.5. Native regression testing is pending.
Classic uses the game font when available and falls back to the VISE overlay font. Letter shapes can differ in fallback mode. Gauge layout and controls stay the same.
On Classic and other overlay runners, let the game load with movement keys released. Tap W in gameplay, wait at least three seconds, then scroll. Gentle requests the game font data at startup and draws only after activation.

1. Close the game and extract **Gentle-1.1.2-rc1.zip**.
2. Copy `Gentle.asi` and `Gentle.ini` into the active VISE plugins directory (Tequila Native `native/plugins/`, Classic `plugins/`).
3. Launch the game. Assists start enabled.

**Updating?** Replace only `Gentle.asi`. Remove older copies of GentleKeys, PressureKeys or AnalogueKeys before launching. See [migration notes](GUIDE.txt) to keep your settings.

## Make it yours

- **Ctrl + Shift + M** opens settings. Rebind keys, tune the steering curve and resize the HUD.
- **Tap Z** to toggle shared assists. Steering has its own **/** switch.
- **Ctrl + Shift + G** turns the whole mod off or back on.

Using custom Q/E bindings? Turn off **Vehicles → Q / E indicators** to leave those keys to your runner. Pose alignment varies by surface.

[Privacy and bug reports](SECURITY.md) · [Release notes](CHANGELOG.md) · [VISE SDK licence](VISE-LICENSE.txt)
