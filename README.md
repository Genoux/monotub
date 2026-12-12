<img src="server/public/icon.svg" width="80" alt="">

# Monotub

Monotub keeps a tub of edible mushrooms at the right humidity. An ESP32 reads one
humidity sensor and switches a mister and a fan. Open the home server's web
panel on your phone or computer to check the latest readings and take over.
There's also a [terminal client](tui/README.md).

![The Monotub panel with the tub in its healthy band](.github/assets/screenshot.png)

## Set up

Copy `esp32/include/secrets.h.example` to `esp32/include/secrets.h`, fill in
your Wi-Fi, and flash the board over USB:

```sh
cd esp32 && pio run -e esp32dev -t upload
```

Follow the [private deployment instructions](docs/setup.md#private-deployment)
to set the allowed devices in `.env` and start Compose, or run locally next to an MQTT broker with
`cd server && bun run dev`. Open the server in a browser or
[add the panel to your iPhone Home Screen](docs/setup.md#web-panel).

How the humidity rules work is in [docs/rules.md](docs/rules.md). Flashing over
Wi-Fi, moving the box and deploying the server are in [docs/setup.md](docs/setup.md).

## Develop

```sh
scripts/check
```
