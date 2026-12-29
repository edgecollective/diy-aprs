# Hardware

`heltec-aprs-tnc/` is a KiCad 10 project for the interface between a Heltec
WiFi LoRa 32 V3 and a Baofeng UV-5R. `schematic.pdf` is a copy to read without
KiCad.

It is a draft: the circuit works on a breadboard, but no circuit board has been
laid out or made from it.

It uses different pins from the breadboard wiring in the main README, because
GPIO2, GPIO5 and GPIO7 can control the LoRa amplifier on a Heltec V4:

| Signal | Breadboard | Circuit board |
|---|---|---|
| Receive audio in | GPIO6 | GPIO6 |
| Transmit audio out | GPIO2 | GPIO48 |
| PTT | GPIO5 | GPIO47 |
| GPS data in | GPIO7 | GPIO39 |
| Test trigger | GPIO4 | GPIO4 |
| I2C sensors, SDA and SCL | Not used | GPIO41, GPIO42 |

Build `heltec-v3-pcb`, or `heltec-v3-pcb-test` for the test transmit feature.
There is no V4 firmware yet.

The [revised pins guide](https://edgecollective.io/diy-aprs/docs/heltec_v3_revised_pins.html)
shows how to test these pins on a breadboard.

## Changes to make before laying out the board

Breadboard testing showed the radio's own signal and electrical noise getting
into the circuit. These parts aren't in the schematic yet, and haven't been
tested:

| Where | Add |
|---|---|
| Q1 base to emitter | 10 to 47 nF, close to Q1 |
| Q1 collector (PTT) to GND | 1 to 10 nF, close to Q1 |
| GPIO6 to GND | 10 nF, close to the Heltec |
| 3.3 V to GND, near R2 | 10 uF and 100 nF |
| GPIO4 to GND, and to 3.3 V | 100 nF, and a 10k pull-up |

See the [debugging page](https://edgecollective.io/diy-aprs/docs/debug.html#stuck)
for what went wrong and why.

## Credits

The Heltec symbol and footprint in `lib/` are from
[heltec-lora32-kicad](https://github.com/The1TrueJoe/heltec-lora32-kicad) by
Joseph Telaak, under the MIT licence in that folder. The V4 parts and 3D models
were left out. `diy-aprs.pretty` holds our own footprints.
