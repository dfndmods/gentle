# Privacy and reporting

Gentle runs inside the game. It reads key states, observes mouse messages on game threads and uses VISE hooks to adjust controller input. It reads game memory to check menu state. The settings panel can temporarily toggle Tequila Native mouse look. Gentle leaves raw mouse movement intact. The settings panel briefly suppresses right-stick look while active.

Preferences and last-used values are saved beside the plugin in `Gentle.settings.ini` and `Gentle.state.ini`. Gentle reads its configuration from `Gentle.ini` and can copy older settings on first use.

Gentle logs no routine startup or font messages. It can warn once per session for failed input setup and once for failed HUD registration on the deferred overlay path. VISE may log its own status and performance messages. Gentle has no network client, telemetry or screenshot capture. The runner, game and other plugins have their own behaviour.

For gameplay bugs, include your runner version, steps to reproduce and the controls used. Keep full logs and settings files private.

For a sensitive report, use GitHub private vulnerability reporting if available. Otherwise ask for a private contact channel without posting the details publicly.
