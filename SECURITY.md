# Privacy and reporting

Gentle runs inside the game. It reads key states, observes mouse messages on game threads and uses VISE hooks to adjust controller input. It reads game memory to check menu state. The settings panel can temporarily toggle Tequila mouse look.

Preferences and last-used values are saved beside the plugin in `Gentle.settings.ini` and `Gentle.state.ini`. Gentle reads its configuration from `Gentle.ini` and can copy older settings on first use.

Gentle writes diagnostics to the host log. These can include control actions, pressure settings, game build details and timing. Gentle has no network client, telemetry or screenshot capture. The runner, game and other plugins have their own behaviour.

For gameplay bugs, include your runner version, steps to reproduce and relevant `GK1000` lines from `native/vise.log`. Remove personal paths and identifiers. Keep full logs and settings files private.

For a sensitive report, use GitHub private vulnerability reporting if available. Otherwise ask for a private contact channel without posting the details publicly.
