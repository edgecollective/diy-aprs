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
| `docs/build-guide.html` | Wiring diagrams, tests and troubleshooting. Download it and open it in a browser |
| `firmware/` | ESP32APRS_Audio, modified for the Heltec V3 |
| `tools/send_test_packet.py` | Sends one test packet over USB (needs `pyserial`) |

## Wiring

| Heltec pin | Use |
|---|---|
| GPIO6 | Receive audio in, biased to about 0.55 V |
| GPIO2 | Transmit audio out |
| GPIO5 | PTT, high to transmit, through an NPN transistor |
| GPIO4 | Test trigger, test build only |
| GPIO7 | GPS data in, 9600 baud, optional |

Connect these through the circuits in the build guide, not directly to the radio.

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

**The test build transmits** when you hold PRG for 2 seconds or touch GPIO4 to
GND. Position beacons are public and are repeated by digipeaters. Go back to the normal build when you finish testing.

The Heltec starts a Wi-Fi network named `ESP32APRS_Audio`, password
`aprsthnetwork`. Its settings page is at http://192.168.4.1 (login `admin` /
`admin`). These are the upstream project's public defaults, so change them.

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
- added a receive audio level page and an optional test transmit feature
- added GPS input on GPIO7 and a test position beacon
- fixed PRG button handling, and kept the screen always on
- fixed a file name that broke builds on Linux
- left out the upstream `doc/` and `image/` folders and editor settings

This repository is licensed under the GPLv3; see `LICENSE`. Bundled libraries in
`firmware/lib` and `firmware/lib_extra` keep their own licences.
