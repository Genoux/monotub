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

## Running the server

Locally, from source, with a throwaway broker:

```sh
docker run --rm -p 1883:1883 eclipse-mosquitto:2 mosquitto -c /mosquitto-no-auth.conf
cd server && bun run dev
```

Deployment runs the published image: tagging a release makes CI push
`ghcr.io/genoux/monotub-server` (the Services standard). Paste `compose.yaml` into Portainer or a ZimaOS
custom app; set `MONOTUB_VERSION` to pin a version and `HTTP_PORT` to move the panel. The first
published package must be made public once in the GitHub package settings.

## Panel and desktop widget

The server serves the control panel at `https://monotub.tail2e56f0.ts.net` (tailnet only). On an
iPhone, open it in Safari and use Share › Add to Home Screen.

The desktop widget wraps the same page in a fixed 560×220 frameless window with a tray icon. When the server is unreachable it shows a "connecting" screen and opens the panel as soon as it answers:

```sh
cd desktop && cargo build --release
install -Dm755 target/release/monotub ~/.local/bin/monotub
```

Left-click the tray icon to show or hide it; closing the window only hides it. Launching it again
shows the running widget instead of adding a second tray icon. The tray menu's **Start at login**
checkbox adds or removes its login entry; to turn the widget off for good, untick it and choose **Quit**. The `?` button in the panel explains the current automation rules, using the values the device reports.
