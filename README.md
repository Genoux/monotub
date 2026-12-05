<img src="desktop/icons/icon.svg" width="80" alt="">

# Monotub

Monotub keeps a tub of edible mushrooms at the right humidity. An ESP32 reads one
humidity sensor and switches a mister and a fan. A server, a terminal UI and a
desktop widget show what it's doing and let you take over.

![The Monotub panel with the tub in its healthy band](.github/assets/screenshot.png)

## Set up

Copy `esp32/include/secrets.h.example` to `esp32/include/secrets.h`, fill in
your Wi-Fi, and flash the board over USB:

```sh
cd esp32 && pio run -e esp32dev -t upload
```

Run the server from `compose.yaml`, or locally next to an MQTT broker with
`cd server && bun run dev`. The desktop widget is optional:

```sh
cd desktop && cargo build --release
```

How the humidity rules work is in [docs/rules.md](docs/rules.md). Flashing over
Wi-Fi, moving the box and deploying the server are in [docs/setup.md](docs/setup.md).

## Develop

```sh
scripts/check
```
