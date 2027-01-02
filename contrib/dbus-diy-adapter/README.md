# Passive D-Bus sniffer for Siemens WM14Q340 and SN66P052EU (ESP32, no adapter plug)

A listen-only D-Bus adapter made from three off-the-shelf modules, one resistor and some wire.

| Appliance | Model | Config file |
|---|---|---|
| Washing machine | Siemens WM14Q340 (board EPW65924) | `bsh-dbus-wm14q340.yaml` |
| Dishwasher | Siemens SN66P052EU | `bsh-dbus-sn66p052eu.yaml` |

> [!WARNING]
> Mains voltage is present inside these appliances, and the D-Bus is **not guaranteed to be isolated from earth**. A low voltage *between* the three wires says nothing about their voltage *to earth*. Treat them as hazardous whenever the appliance is plugged in. Never connect the adapter to the appliance and a computer (USB) at the same time. Read the [safety notes](https://github.com/hn/bsh-home-appliances#warning). You do this at your own risk, and it may void your warranty.

![Overview of the build](photos/overview.jpg)

The lever connectors between the ESP32 and the two other modules (5 V, GND, 3V3, DATA) are optional but recommended. They let you separate the ESP from the rest of the circuit, e.g. for flashing via USB and for easier fault finding.

> [!IMPORTANT]
> Unplug the appliance before opening or closing the connectors. Before connecting USB, open **all four**; a single remaining wire still links your computer to the appliance.

## Parts

- ESP32-C6 dev board (DevKitC-1 style, N4 module). The washing machine config targets a classic ESP32 dev board (`esp32dev`) instead; both use GPIO18 as RX.
- MP1584EN adjustable buck converter module
- 4-channel bidirectional level shifter (4 x BSS138, 10 kΩ pull-ups), one channel used
- 470 Ω resistor in series with DATA (inside the heat shrink on the HV1 wire)
- Copper wire, lever connectors, heat shrink

## Wiring

![Wiring diagram](wiring.svg)

| From | To |
|---|---|
| D-Bus VBUS (red lead) | buck IN+ |
| D-Bus GND (black lead) | buck IN− |
| D-Bus DATA (green lead) | 470 Ω → level shifter HV1 |
| buck OUT+ (5 V) | ESP `5V` and level shifter HV |
| buck OUT− | ESP `GND` |
| ESP `3V3` | level shifter LV |
| level shifter LV1 | ESP GPIO18 |

The GND pads of the level shifter are left unconnected in this build: the BSS138 channel circuit itself does not use them. [SparkFun's guide](https://learn.sparkfun.com/tutorials/bi-directional-logic-level-converter-hookup-guide/all) for its equivalent board asks for GND to be connected, so connect it if your module differs or you see problems.

| Buck converter | Level shifter | ESP32-C6 |
|---|---|---|
| ![Buck](photos/buck-converter.jpg) | ![Level shifter](photos/level-shifter.jpg) | ![ESP32-C6](photos/esp32-c6.jpg) |

## Before connecting to the appliance

1. Power the buck converter from a bench supply (9 to 13.5 V) **with its output disconnected from the ESP**, and set the trim pot to 5.0 V. The module is adjustable and may arrive set to a voltage that destroys the ESP.
2. Flash the ESP over USB while it is not connected to the appliance. Use OTA afterwards.
3. Do not configure a TX pin. The level shifter is bidirectional, so listen-only is ensured by the firmware alone.

## Identifying the D-Bus lines

1. Unplug the appliance and open it.
2. Look for a 3-wire cable running between the control panel module and the power module. In both of my appliances these are three red wires running together.
3. Strip a short section of insulation on each wire **without cutting it** (e.g. with a wire stripper). Stagger the spots so they cannot touch each other.
4. Solder a sufficiently long lead to each spot, then insulate all bare copper with insulating tape.
5. Route the leads out of the appliance and protect the free ends, e.g. with lever connectors. Treat them as potentially carrying high voltage.
6. Attach your multimeter while the appliance is still unplugged, and refit covers as far as possible. Then plug it in and switch it on without touching leads or probes:
   - Dishwasher: the display must be lit.
   - Washing machine: the program knob must not be in the "Off" position and the display must be lit.
7. Measure DC voltage between all three pairs (1–2, 1–3, 2–3) and **note the sign** (which lead the red and black probes are on). Switch off and unplug before moving probes.
8. Identify the lines:
   - **GND** is the lead against which both others read positive.
   - **VBUS (V+)** is the one with the highest voltage against GND.
   - **DATA** is the remaining one.

| Pair | Washing machine | Dishwasher |
|---|---|---|
| VBUS to GND | about 9 V | about 13.5 V |
| DATA to GND | about 4.3 to 5 V | about 4.3 to 5 V |

DATA is a 5 V TTL signal, so the reading may fluctuate while frames are transmitted. On a washing machine, DATA–GND and VBUS–DATA are close together, which is why the sign matters. At the 3-pin connector DATA is the centre pin, which makes a good cross-check. If the readings don't fit, do not connect anything; ask in the [discussions](https://github.com/hn/bsh-home-appliances/discussions) or ask an AI assistant of your choice using your three readings.

Other appliance types may differ (extractor hoods use 5 V VBUS, for which this buck converter setup is not suitable).

## Connecting the module

With the appliance unplugged: **black** lead of the build to GND, **red** to VBUS, **green** to DATA. The colors refer to the leads of the adapter, not to the appliance wires.

If the supply from VBUS drops out on Wi-Fi peaks, limit the transmit power (`wifi: output_power: 10dB`).

## Configuration

Both YAML files are standalone. Create a `secrets.yaml` next to them with `wifi_ssid`, `wifi_password`, `fallback_ap_password` and `api_encryption_key`. OTA is encrypted with the API key (ESPHome 2026.9.0 or newer). If a device currently runs firmware with an OTA password, flash these configs once via USB, disconnected from the appliance. Entity names and states are in German.

## Findings: washing machine WM14Q340

All entities in the config are confirmed on this model. Mappings are based on the WM14Q441 config plus own sniffer logs.

| DS.CC-CC | Meaning |
|---|---|
| 26.12-00 | x[0]: door, 0 = closed/unlocked, 1 = closed/locked, 2 = open |
| 26.12-00 | x[2] & 0x80: water detected |
| 26.12-00 | x[2] & 0x04: spin phase |
| 26.12-00 | x[3] & 0x01: 180 s window after locking/unlocking |
| 26.11-01 | state: 0 = stopped/ready, 1 = finished, 2 = running, 3 = paused |
| 26.17-01 | program started |
| 26.10-20 | program module (3, 4, 5, 6, 9, 13, 15, 16, 20, 23, 26, 28) |
| 2a.16-00 | remaining time in minutes |
| 15.11-00 | 1 = start/resume, 3 = start with delay, 6 = delay expired, 0 = pause |
| 14.10-xx | program, temperature, spin speed, options |

Notes:
- 14.10-xx is only sent on program selection or change, often before the ESP has booted. 14.10-08 (no spin) is sent at the end of every program.
- Remaining time arrives only sporadically, mainly on module changes. After "finished" it is reset to 60, which is not a real value.
- Adding laundry: press start → state "paused" → door unlocks → open/close → press start → door locks, state "running".
- No frame was found for heater or pump, and unbalance data (17.40-10) is not delivered on this model.

## Findings: dishwasher SN66P052EU

All entities in the config are confirmed on this model.

| DS.CC-CC | Meaning |
|---|---|
| 25.20-08 | x[0]: remaining program minutes; x[1..2]: constant 44 4c; x[3]:x[4]: total h:min incl. start delay; x[5]: 0; x[6]:x[7]: program h:min |
| 17.10-12 | start delay, x[1] = hours, x[2] = minutes, counts down every minute (arrives with DS 17, not 25) |
| 24.20-06 | rinse aid, salt, door |
| 17.10-00 | program options |
| 27.20-07 | operating state |
| 25.20-12 | power on/off |
| 26.20-02 | error bits |
| 17.10-13 | start button |
| 25.20-00 | progress in % |
| 25.20-05 | program phase |
| 17.10-11 | selected program |

The dishwasher config needs ESPHome 2026.11.0 or newer (see the repository's ESPHome documentation).

## Credits

The configs build on [hn/bsh-home-appliances](https://github.com/hn/bsh-home-appliances) (© Hajo Noerenberg), the WM14Q441 config (© 2025 fkzle, GPL-3.0) and dishwasher configs from `contrib/`.
