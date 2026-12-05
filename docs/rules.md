# Humidity rules

This project controls a monotub with one humidity sensor, one fan relay, and one mist relay.

The box runs in one of three **modes**. In the two automated ones, the humidity is
classified into a **band**, and the mist and fan actions are read straight off a single
table. The firmware knows nothing about mushrooms; species live in the server's presets
(`server/src/domain/monotub/presets.json`), which only send numbers to the box.

## Quick Rule Chart

```mermaid
flowchart TD
  A[Mode] -->|manual| M[FAN and MIST switches drive the relays]
  A -->|colonize| C[Fan and mist held off · bands only watched · too_dry raises an alert]
  A -->|fruit| F{Smoothed RH}
  F -->|below dry_below| D1[TooDry: mist ON]
  F -->|dry_below–band_high| D2[Recovering / Healthy: mist hold]
  F -->|at/above band_high| D4[Drying / TooWet: mist OFF · extra vent nudges]
  A -->|fruit| T[Fresh-air timer: fan fae_on every fae_on + fae_off seconds, whatever the RH]

  H[A new band must hold for band_hold seconds before its action engages]
  S[Simulation ON] --> S1[Use simulated RH instead of sensor RH] --> F
```

## Who Controls What

The ESP32 is the source of truth for the relays. The server, panel and TUI only send
commands and display the latest ESP32 status.

- **Manual** (service mode): FAN and MIST toggle the relays; humidity changes nothing.
  Leaving an automated mode for manual keeps the relays as they are at that moment.
- **Colonize**: both relays held off. Fresh air during spawn run cues early fruiting and
  dries the surface; the tub makes its own humidity. The bands still classify, so a
  drying tub shows as `too_dry` and the server raises an alert.
- **Fruit**: mist follows the band table, the fan runs on the fresh-air timer for CO2 and
  adds vent nudges when RH is above `band_high`.

Picking a preset stage in the panel's grow dialog (AUTO) sends its band edges and
fresh-air timer, then the preset label (`lions-mane/grow`), then the mode:
`colonize` → Colonize, `pin` and `grow` → Fruit. The box stores the label and the date
the mode last changed (NTP), so the panel and tray can show `Lion's mane · grow · day 3`.

## The Band Table

This single table is the whole control law.

| Band       | RH range            | Mist | Fan         |
| ---------- | ------------------- | ---- | ----------- |
| TooDry     | below `dry_below`   | ON   | off         |
| Recovering | `dry_below`–`band_low`  | hold | off     |
| Healthy    | `band_low`–`band_high`  | hold | off     |
| Drying     | `band_high`–`wet_above` | OFF  | nudge   |
| TooWet     | at/above `wet_above`    | OFF  | nudge   |

Default band edges:

- `dry_below`: `85%`
- `band_low`: `86%`
- `band_high`: `88%`
- `wet_above`: `92%`

The four edges are explicit and independent — moving one does not shift the others.
They must stay ordered (`dry_below ≤ band_low ≤ band_high ≤ wet_above`); an out-of-order
change is rejected.

## Band Hold (the one debounce)

A newly entered band must hold continuously for `band_hold` seconds (default `10s`)
before its action engages. Until then the previous band's action stays in effect. This
is the only timing guard in the system — it replaces all the old persist timers,
cooldowns, and pulse caps. A brief humidity spike that clears before `band_hold` never
changes anything.

While a transition is pending, the TUI shows `settling Ns`.

## Mist Rules

Mist follows the table's mist column, which is deliberate hysteresis:

- Below `dry_below` (`85%`): mist ON.
- Above `band_high` (`88%`): mist OFF.
- In between (`85–88%`): mist holds its previous state.

That hold zone prevents the mist relay from flickering around one exact number. In
Colonize the mist stays off; in Manual `m` toggles it.

## Fan Rules (Fruit)

Two independent duty cycles share the fan relay; the fan runs when either is on.

- **Fresh air**: `fae_on` seconds every `fae_on + fae_off` seconds, whatever the humidity
  (default `15s` / `585s`). Sources state fresh air as air exchanges per hour or CO2 ppm,
  which this box cannot measure, so the timer is a starting point to calibrate on the tub.
- **Vent nudge** (`Drying` and `TooWet`, at/above `band_high`): `vent_on` seconds on,
  `vent_off` seconds off (default `5s` / `90s`).

Each cycle remembers when it last stopped. A cycle that restarts within its off period
waits out the rest of it first: a 5 s vent drops RH out of `Drying`, which stopped the
cycle, and RH climbed back within ~45 s, so every return vented at once and the fan ran
every ~50 s instead of every 95 s (measured 2026-12-05 on the tub).

## If the Sensor Fails

- Fruit: mist held ON, fresh air keeps its timer, vent nudges stop.
- Colonize: everything stays off; the server alerts `Sensor not reading`.

## Simulation Rules

Simulation mode lets you test the rules without changing the real chamber humidity.

In the TUI Sensor section:

- `s` toggles simulation ON/OFF.
- `+` increases simulated humidity.
- `-` decreases simulated humidity.

When simulation is ON:

- The ESP32 uses the simulated humidity instead of the SHT31 humidity.
- The TUI shows `SIM`.
- Automation reacts exactly as if the real sensor had that humidity.

When simulation is OFF, the ESP32 goes back to using the real SHT31 sensor.

## Relay Sync Rules

On ESP32 boot:

- Relays are held OFF for `5s`.
- After the boot delay, the ESP32 force-applies the desired fan and mist relay states.

In the TUI Device section, `y` forces a relay resync — making the physical relay outputs
match the ESP32's current software state.

## TUI Key Rules

Fan section:

- `x` toggles manual fan only in Manual mode.
No fan timing edits are exposed in the TUI; nudge timing is configured over MQTT / the
server API.

Mist section:

- `m` toggles manual mist only in Manual mode.

Sensor section:

- `s` toggles simulation.
- `+` increases simulated humidity.
- `-` decreases simulated humidity.

Automation section:

- `a` toggles between Fruit and Manual (the TUI does not pick presets; use the panel).

Device section:

- `y` resyncs relays.

Global:

- `Tab` changes section.
- `l` shows logs.
- `?` shows help.
- `q` quits.
