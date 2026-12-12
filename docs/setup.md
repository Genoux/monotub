# Setup

## Flashing the ESP32

Copy `esp32/include/secrets.h.example` to `esp32/include/secrets.h` and fill in Wi-Fi. MQTT defaults to `homeserver.local`: name the broker's machine `homeserver` and the board finds it by mDNS whatever its IP. To point a running board elsewhere, send `mqtt host[:port]` over USB serial (115200 baud); it is saved on the board.
Leave `OTA_PASSWORD` as it is: the first build replaces it with a random password and prints it
once. Save it if you will flash from another computer. To get a new one, delete the
`OTA_PASSWORD` line and flash over USB again.

The first flash goes over USB:

```sh
cd esp32 && pio run -e esp32dev -t upload
```

After that, flash over Wi-Fi. The board answers as `monotub.local` (or use its IP). The password
is read from `secrets.h`; set `MONOTUB_OTA_PASSWORD` only to override it:

```sh
cd esp32 && MONOTUB_OTA_HOST=monotub.local pio run -e esp32dev-ota -t upload
```

The board connects back to the flashing computer on TCP port 3233, so a host firewall must allow
it from the LAN, for example `sudo ufw allow from 192.168.86.0/24 to any port 3233 proto tcp`.

Both relays switch off when the update starts and stay off through the reboot and the boot delay;
a failed update hands them back to the controller.

## Moving the box

The board remembers the last Wi-Fi it joined. A fresh board starts with `WIFI_SSID` from
`secrets.h`; after that the saved network wins, so changing `secrets.h` and reflashing does not
move a configured board. When that network is not reachable at boot, it opens a setup hotspot for 3 minutes:

1. On your phone, join the Wi-Fi `monotub-setup`. Its password is the `OTA_PASSWORD` from
   `secrets.h`.
2. The setup page opens by itself (otherwise browse to `http://192.168.4.1`). Pick your network
   and type its password.
3. The board joins it and keeps it. Unplug it and plug it back in to get the hotspot again if you
   missed the 3 minutes.

Humidity control keeps running while the hotspot is open. The broker must still be reachable as
`homeserver.local` on the new network (see the `mqtt` serial command above to point it elsewhere).
Update the LAN addresses in the server's `.env` when moving either device.

## Running the server

Locally, from source, with a throwaway broker:

```sh
docker run --rm -p 127.0.0.1:1883:1883 eclipse-mosquitto:2 mosquitto -c /mosquitto-no-auth.conf
cd server && bun run dev
```

## Private deployment

The home server uses `compose.yaml` with the published `ghcr.io/genoux/monotub-server`
image. Copy `.env.example` to `.env` beside the Compose file and set these values.

- `MQTT_BIND_IP` is the home server's LAN IPv4 address.
- `ESP32_IP` is the board's LAN IPv4 address. Reserve both LAN addresses in DHCP.
  MQTT uses the source address to filter connections. A different device assigned
  the board's address would inherit that access.
- `PANEL_CLIENTS` is a quoted, space-separated list of individual Tailscale
  IPv4 and IPv6 addresses for the devices allowed to open the panel.
  Update the list when adding, replacing or retiring a device.

Run `docker compose -p monotub up -d` from the directory containing both files.
After a change to the addresses, run the same command to refresh the gateway.
Keep the broker and web server ports unpublished. Only the gateway binds
the LAN address for MQTT and loopback for the web panel.

Point Tailscale Serve at `http://127.0.0.1:8001`. Set `HTTP_PORT` to change
the local port and update the proxy target to match. The gateway trusts the
last `X-Forwarded-For` address only from the Docker host. Use a local proxy
that sets this to the actual client address. Opening the local port directly
without a forwarded client address returns 403.

## Web panel

Connect to Tailscale and open [Monotub](https://monotub.tail2e56f0.ts.net/) in
your browser. The home server serves the panel and its API, so you can turn
off your PC and still check the tub from your phone.

On iPhone, open the link in Safari and choose **Share › Add to Home Screen**.
Keep Tailscale connected when you open the app away from home. Check the
last report time for freshness. The **?** button explains the current rules.

Tap the preset name to preview the settings for each phase. The **Active**
label marks the current preset. Choose **Use** to apply the preview, or close
the picker to cancel. Tapping **Colonize** or **Fruit** changes the phase
immediately. **AUTO** controls whether the device runs those settings.
