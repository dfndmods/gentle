# Gentle 1.1.2-rc1

First public release candidate for Tequila Classic compatibility.

- Install in `plugins/` for Classic or `native/plugins/` for Native. Existing users can replace only `Gentle.asi`.
- Classic waits for gameplay input before starting the HUD and input hooks. Tap W in gameplay, wait at least three seconds, then scroll.
- Gauges and previews use the VISE overlay font when the game's font is unavailable. Letter shapes can differ. Bars remain visible independently of font loading.
- Closing settings releases camera suppression separately from the mouse button guard. On Classic, camera movement behind the panel may still occur.
- Gentle logs only setup failures. Routine startup and font fallback messages are silent.
- Known issues include a brief hitch on first activation. Please report startup or camera problems with your runner and VISE versions.

# Gentle 1.1.0

- **Gentle Sprint** — hold Shift and scroll to set your pace. The white marker on the mint green gauge separates fast walking (1–75%) from running (76–100%). Shift + middle-click restores full sprint. You can also adjust Sprint under Move.
- **Gentle Walk** — scroll to adjust walking independently from 1–100%. The pink gauge remembers your pace when you release Shift.
- **Gentle Kayak** — hold W and scroll between Slow, Normal, Fast and Fastest. Slow uses steady partial pressure. Normal uses full forward input. Fast adds a light boost that can be subtle. Shift + W temporarily selects Fastest.
- **Gentle Sail** — hold Space with A or D for a hard turn, even with Shift held. The shortcut stays out of the way when focusing on an NPC.
- Removed Gentle’s diagnostic logging.

# Gentle 1.0.1

- **Gentle Sail and Gentle Flight** — switch automatically between land, water and air. Each remembers its own throttle position, acceleration and braking ranges, reset position and steering strength. Use **Vehicles** or **Steer** to edit profiles. Kayaks keep their paddling controls.
- **Full speed on first install** — walking and driving start at 100%. **Scroll** to adjust. **Middle-click** restores 40% on foot or 50% in a vehicle. Both reset values are customisable.
- **Steering memory** — Gentle remembers whether **/** was enabled. Choose **Move → Assists at launch → Resume previous state** to remember your **Z** preference too.
- **Pool** — holding **F** to adjust spin now keeps **W/S** from taking over shot power. Release **F** for normal shots.
- **Gym** — exercise events help detect sets without screen capture. Hold **both mouse buttons** to lift and **scroll** to adjust release speed. If automatic detection misses a set, hold both buttons and tap **Z**.

# Gentle 1.0.0

First public release by DFND · Immersive M/KB controls for GTA VI

- Set walking pace, throttle and braking with the mouse wheel. Tune steering separately.
- Pedal or paddle with **W** and swim forward underwater with **Shift**.
- Aim in pool with the mouse, add spin and position the cue ball with **WASD**.
- Lower weights gradually and control both triggers independently.
- Lean against vehicles and walls, sit on ledges and shuffle idle poses.
- Customise key bindings, pressure curves and HUD size in **Ctrl + Shift + M**.

Download **Gentle-1.0.0.zip** for the plugin. Close the game and copy the two files inside `plugins` to `native/plugins`. Existing Gentle users only need the new ASI.

Built for Tequila Native with VISE 1.0.0 and game build 1.0.2.1. Use in offline single-player. Custom runner bindings can conflict with Q/E indicators. Exit pool with **P** before returning to other activities.
