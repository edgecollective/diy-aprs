# diy-aprs

A two-way APRS TNC made from a Baofeng UV-5R, a Heltec WiFi LoRa 32 V3 and a
cut-up two-pin headset cable. The interface needs only 1k and 10k resistors, a
few capacitors and one NPN transistor.

It decodes received packets onto the Heltec's screen, keys the radio by itself,
and works as a KISS TNC over USB at 115200 baud. The Heltec's LoRa radio is not
used yet.

**You need an amateur radio licence to transmit.** Test at low power into a
dummy load, off the APRS frequency.

## What's here

| Folder | Contents |
|---|---|
| [Build guide](https://edgecollective.io/diy-aprs/docs/build-guide.html) | Wiring diagrams, tests and troubleshooting, from `docs/` |
| [Debugging page](https://edgecollective.io/diy-aprs/docs/debug.html) | Screen messages, voltages to check, and fixes |
| [Revised pins guide](https://edgecollective.io/diy-aprs/docs/heltec_v3_revised_pins.html) | The build guide for the circuit board's pins, partly tested |
| `firmware/` | ESP32APRS_Audio, modified for the Heltec V3 |
| [`hardware/`](hardware/) | KiCad schematic of the interface circuit |
| `flash/flash.sh` | Flashes saved firmware without an internet connection |
| `tools/send_test_packet.py` | Sends one test packet over USB (needs `pyserial`) |

## Wiring

| Heltec pin | Use |
|---|---|
| GPIO6 | Receive audio in |
| GPIO2 | Transmit audio out |
| GPIO5 | PTT, high to transmit |
| GPIO7 | GPS data in, optional |
| GPIO4 | Test trigger, test build only |
| 3V3, GND | Receive bias, and ground shared with the headset cable |

Do not connect the radio straight to these pins. Use the circuits below. The
[build guide](https://edgecollective.io/diy-aprs/docs/build-guide.html) adds radio settings, step-by-step tests and
troubleshooting.

### Headset cable

![Contacts on the 3.5 mm and 2.5 mm plugs](docs/images/plugs.svg)

| Plug contact | Signal | Should beep at, on the headset's button board |
|---|---|---|
| 2.5 mm sleeve | Ground | One side of the PTT button |
| 2.5 mm tip | Speaker | One earpiece wire |
| 3.5 mm ring | Mic | One mic pad |
| 3.5 mm sleeve | PTT | The other side of the PTT button |

This is the usual Baofeng pinout, but clone headsets vary. Check yours with a
meter, unplugged from the radio. Remove the headset's own microphone, or it will
add room noise to your packets.

### Receive audio

![Receive circuit](docs/images/receive.svg)

- The series 10k and the capacitor pass the speaker audio and block DC.
- The 10k to 3V3 and two 1k to ground hold GPIO6 at about 0.55 V, so the audio
  can swing up and down around it. Measure this before plugging in the radio.
- Start with the volume very low. GPIO6 must never go above 3.3 V.

Set squelch to 0, then turn the volume up until the Heltec's screen says `OK`
and the hiss reads about 200 to 500 mV.

### Transmit audio

![Transmit audio circuit](docs/images/transmit.svg)

- GPIO2 sends fast pulses. The first 1k and the 47nF capacitor smooth them into
  audio.
- The other resistors cut it to roughly 10 mV peak to peak, which suits the mic
  input. The last 1k sets the level: use two in series for about twice as loud,
  or two in parallel for about half.

### PTT

![PTT circuit](docs/images/ptt.svg)

- The transistor acts as the PTT button, joining PTT to ground.
- The 10k keeps it off while the Heltec starts up.
- The drawing shows a 2N3904. Other NPN transistors work, but check the pin
  order.

### GPS (optional)

| GPS | Heltec |
|---|---|
| VCC | 3V3, if the module accepts 3.3 V |
| GND | GND |
| TX | GPIO7 |
| RX | Not connected |

Tested with a NEO-6M at its default 9600 baud. The top right of the screen shows
`G:NONE`, `G:WAIT` or `G:FIX`.

## Build and flash

Install [PlatformIO](https://platformio.org/). Unplug the headset from the radio
before flashing.

```
cd firmware
pio run -e heltec-v3 -t upload
```

For bench testing, use the test build with your own callsign, without an SSID:

```
APRS_CALL=YOURCALL pio run -e heltec-v3-test -t upload
```

It sends your GPS position if there is a fix. To send a fixed position when there
is none, add `APRS_POSITION=4200.00N/07100.00W-` with your own coordinates in
degrees and minutes. With neither, it sends a plain status message.

**The test build transmits** when you hold PRG until the screen says
`LET GO TO SEND`, then release it, or when you hold GPIO4 to GND for half a
second. Position beacons are public and are repeated by digipeaters. If the GPS
loses its fix, the last known position is sent, however old. Go back to the
normal build when you finish testing.

Choose the build that matches your wiring:

| Build | PTT | Audio out | GPS in | Test transmit |
|---|---|---|---|---|
| `heltec-v3` | GPIO5 | GPIO2 | GPIO7 | No |
| `heltec-v3-test` | GPIO5 | GPIO2 | GPIO7 | Yes |
| `heltec-v3-pcb` | GPIO47 | GPIO48 | GPIO39 | No |
| `heltec-v3-pcb-test` | GPIO47 | GPIO48 | GPIO39 | Yes |

The first two match the wiring above. The `pcb` builds are for the
[circuit board](hardware/), and are only partly tested.

The Heltec starts a Wi-Fi network named `ESP32APRS_Audio`, password
`aprsthnetwork`. Its settings page is at http://192.168.4.1 (login `admin` /
`admin`). These are the upstream project's public defaults, so change them.

## Flash without internet

`flash/flash.sh` puts a saved copy of the firmware on the Heltec. It needs
neither PlatformIO nor a connection, so it suits a field laptop. It runs on
Linux.

### Set it up once, while online

1. Build the firmware as above.
2. Download `esptool` for your computer from
   [Espressif's releases](https://github.com/espressif/esptool/releases), and put
   the `esptool` file in `flash/tool/`.
3. From the top folder of this repository, save a copy of the build:

```
mkdir -p flash/aprs-tnc
cp firmware/.pio/build/heltec-v3/{bootloader,partitions,firmware}.bin flash/aprs-tnc/
cp ~/.platformio/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin flash/aprs-tnc/
(cd flash/aprs-tnc && sha256sum *.bin > SHA256SUMS)
```

Repeat step 3 whenever you build a version you want to keep. To save the test
build, copy from `heltec-v3-test` instead. Git ignores these folders, because a
test build contains your callsign and any position you set.

### Flash

1. Unplug the headset from the radio.
2. Plug in the Heltec by USB.
3. Run `flash/flash.sh`, then type `y`.

This replaces whatever firmware is on the board.

| Command | Use |
|---|---|
| `flash/flash.sh --list` | Show the saved firmware |
| `flash/flash.sh NAME` | Flash the firmware in `flash/NAME` |
| `flash/flash.sh --erase` | Wipe the board first, including saved settings. Try this if it acts oddly after running other firmware |
| `flash/flash.sh --port /dev/ttyUSB1` | Choose the board when several are connected |

Close anything else that uses the board's USB port first, such as a serial
monitor, or Reticulum's `rnsd` if the board is set up as an RNode. The script
checks for this before it writes anything.

If it can't connect, hold PRG, tap RST, release PRG, and run it again.

## Known problem: the radio can stay keyed

In testing, the radio sometimes kept transmitting after a packet until its own
time-out ended it, about 15 seconds later. In the hang we logged, the Heltec had
released PTT on time, so the likely cause is the radio's signal getting into the
breadboard wiring. Set the radio's time-out (menu 9, TOT) to its shortest, and
test off the APRS frequency. The [debugging page](https://edgecollective.io/diy-aprs/docs/debug.html#stuck) has fixes
to try. They haven't been tested yet.

The firmware also has a safety cutoff for PTT, but it can't release a radio that
is being held on by the wiring.

## Status

Tested on one Heltec V3 with one UV-5R: transmitted packets were decoded by
gqrx, and the Heltec decoded packets off the air. A GPS position beacon reached
aprs.fi through a local digipeater, using a NEO-6M module.

## Credits and licence

The firmware is based on
[ESP32APRS_Audio](https://github.com/nakhonthai/ESP32APRS_Audio) by nakhonthai,
from commit `9a41b72`, modified in December 2026:

- added a Heltec V3 board, its pins and screen detection
- made the audio input channel configurable
- added a screen page with the receive audio level and the last packet, and an
  optional test transmit feature
- added GPS input on GPIO7 and a test position beacon
- added alternative pins for a circuit board
- added a PTT safety cutoff and, in the test builds, a PTT log over USB
- fixed PRG button handling, and kept the screen always on
- fixed a file name that broke builds on Linux
- left out the upstream `doc/` and `image/` folders and editor settings

This repository is licensed under the GPLv3; see `LICENSE`. Bundled libraries in
`firmware/lib` and `firmware/lib_extra` keep their own licences.
