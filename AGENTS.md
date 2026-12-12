# AGENTS.md

Notes on why monotub is built the way it is. Record what was measured or
debugged, and the mistake each decision guards against. The shared rules
(git, commits, releases, local-only demos) are the owner's global standards and
are not repeated here; anything below that departs from them says why.

Read `PRODUCT.md` first.

## Stack

- `esp32/` — firmware, C++ on PlatformIO. Owns the automation; everything else only sets and reads it over MQTT.
- `server/` — Bun + Express. MQTT bridge and HTTP API, runs on the homeserver behind Tailscale.
- `server/public/` — the web panel: one static HTML file, no build step, served by the same Express app.
- `tui/` — Rust + ratatui terminal client of the same HTTP API.
- The panel uses a reflective LCD design with segmented readings and switches on the glass. The web icon source is `server/public/icon.svg`. Render the square iPhone icon with `rsvg-convert -w 180 -h 180 server/public/icon.svg -o server/public/apple-touch-icon.png`. Its viewBox follows the old Linux tile's 896 px bounds so the gradient reaches the edges and iOS rounds the corners once. On 2026-12-12 the fan looked narrow at 180 px. ImageMagick at a 35% grayscale threshold measured 94×94 px before and 112×112 px with the desktop scale. Keep both axes equal.

## Layout

- `scripts/check` — format, lint, types, tests. CI runs exactly this.

## Decisions

- The home server serves the PWA and API on the same origin over tailnet HTTPS. The owner uses an iPhone and needs to check the tub while the PC is off. The panel stays private. On 2026-12-12 the panel and API answered on the home server’s Tailscale route. The Linux wrapper loaded the same page in a fixed 680×400 window. Retiring it lets one layout follow the browser size without a separate window mode.
- The server ships as `ghcr.io/genoux/monotub-server` and `compose.yaml` deploys it. Mosquitto runs the image's built-in `/mosquitto-no-auth.conf` inside the Compose network. It keeps no persistent state. The ESP32 republishes its retained state when it reconnects.
- On 2026-12-12 the LAN returned 200 for both the panel and `/state` on port 8001 despite the private HTTPS URL. Only HAProxy publishes ports now. The local Tailscale and Caddy proxies supply the client address, and the gateway checks the Docker host as the immediate source before trusting the last forwarded address. The deployed tailnet allowed all peers, so `PANEL_CLIENTS` lists individual devices. Both HTTPS routes returned 200 and an unlisted address got 403. The ESP32 has no Tailscale client or MQTT credentials. The gateway accepts its configured LAN address on 1883. A workstation connection was reset and the board reconnected. Keep addresses in the server's private `.env`.
- The humidity graph keeps its history in the page (last 2 min of polls); the server stores no history.
- AUTO runs a preset in one of two phases, Colonize or Fruit (2026-12-05). The first real grow (lion's mane, spawned to master mix) showed AUTO venting a colonizing tub every minute: fresh air during spawn run is what a closed tub must not get. A modes switch (manual / colonize / fruit) and then preset stages were tried the same day and dropped for this: AUTO off is fully manual, AUTO on runs the selected phase, and choosing a preset or phase never toggles AUTO. Colonize keeps the fan off and mists only below the lower edge, as a dry-out guard. Species are data, not firmware: `server/src/domain/monotub/presets.json` holds per phase RH and temperature ranges (and Fruit's fresh-air timer). The file keeps no sources: a new preset's numbers are checked against sources when it is added, not shipped with it. The first four were researched 2026-12-05: lion's mane from two cultivation studies; oyster, shiitake and reishi from vendor guides only, as no extension service publishes per-species numbers. The server turns an RH range into band edges and sends them as one `humidity/bands/set` message, because four separate edge updates can be rejected halfway by the ordering check. Fresh-air timers are unmeasured: calibrate on the tub before fruiting and record the result here.
- Automation is the linear band model: four RH edges (`rh_dry_below`, `rh_band_low`, `rh_band_high`, `rh_wet_above`) split five bands, and the firmware maps each band to one action. The panel lights the band from `current_band` (the band engaged after the hold time, so it matches the relays) and computes it from the edges only when the firmware does not report one.

<!-- - YYYY-MM-DD: decision. Measured: number, how. Guards against: mistake. -->
- The ESP32 finds the MQTT broker by mDNS name, `homeserver.local` (default `MQTT_HOST`; change it on the board with the serial `mqtt host[:port]` command, saved in NVS). Measured 2026-11-09: the board resolved `ZimaOS.local` and then `homeserver.local` and connected, also after a reset. Guards against: the broker moving to a new IP or router and every board needing a reflash; a replacement server just takes the hostname `homeserver`. The ESP32 is not on Tailscale, so the panel's tailnet URL cannot serve this.
- Wi-Fi is set from a setup hotspot (WiFiManager, `monotub-setup`, WPA2 with `OTA_PASSWORD`) instead of compiled-in credentials only: moving the box to another network needed a USB reflash. It runs non-blocking so the control loop keeps regulating while it is open, and closes after 180 s; the saved network is not retried while it is open, so a router that is slow after a power cut is rejoined within ~3 min. `secrets.h` only seeds a fresh board. Measured 2026-11-09 on the board: with the saved network wiped, the hotspot appeared (psk), 6 sensor readings logged while it was open, credentials sent through the page joined `jb-cabine` and MQTT reconnected; the normal build then booted on the saved network. Firmware with it: 954,185 bytes, 72.8% of an OTA slot. Accepted limits (review 2026-11-09): saving credentials blocks the loop ~18 s with the relays held in their current state, and WiFiManager registers `/update` with no HTTP auth (the menu link is hidden; the route needs the hotspot passphrase, which is `OTA_PASSWORD` anyway) and that upload skips the relays-off guard of ArduinoOTA.
- Firmware updates go over Wi-Fi (ArduinoOTA, hostname `monotub`, password `OTA_PASSWORD` in `secrets.h`), after one USB flash; see docs/setup.md › Flashing the ESP32. The esp32dev default partition table already has two OTA slots (`app0`/`app1`, 0x140000 bytes each), so no custom table. Measured 2026-11-08 with `pio run -e esp32dev`: 840,621 bytes, 64.1% of a slot. First Wi-Fi upload that completed, 2026-11-09: espota pins `--host_port=3233` because the board connects back to the host and ufw dropped the random port (auth succeeded, then "No response from device"). Guards against: `ArduinoOTA.handle()` blocks for the whole transfer, so the control loop cannot switch relays mid-update; `onStart` turns both off (mist would otherwise keep running unattended) and `onError` hands them back via `controllerForceApplyOutputs()`.

## Project rules

<!-- Rules that apply only here, or a deliberate exception to the global standards with the reason. -->

