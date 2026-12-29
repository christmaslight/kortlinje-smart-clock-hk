# Hong Kong configuration

Open the local dashboard and authenticate with your own generated admin password.

- **Home:** Quick modes, temporary brightness, display on/off.
- **Schedule:** Morning commute enable and times, Citybus route/stop identifiers, night window and ambient cycle.
- **Settings:** Default mode, day/night/late-night brightness, reduced display writes, Wi-Fi settings.
- **Tools:** Screen preview, basic display tests, live diagnostics and firmware update.

## Bus
The public edition has **zero** configured routes. Enter one to three distinct Citybus routes and six-digit stop IDs from your own selected stops; no route or stop is assumed. Leave unused rows blank. Save routes & restart clears the previous ETA cache. Save with every row empty to disable bus polling. Then optionally enable the morning schedule. Manual BUS mode also works independently once routes are configured.

Citybus only; KMB is not integrated. SET BUS means not configured, WAIT means warming up, NO BUS means all active feeds are healthy and empty, BUS -- means stale/unavailable data. The nearest valid ETA for each route is displayed. ETAs are not guarantees.

## Weather, time and brightness
Weather observations and regional forecast use the public Hong Kong Observatory headquarters reference rather than household coordinates. Hong Kong timezone is fixed by design. Default day brightness 6, night 2 (23:00–07:00), then late-night 1 from 01:00 during the configured night window. Levels and periods are editable. Animations use the same brightness. Reduced display writes is reversible and experimental; it does not repair power or wiring problems.
