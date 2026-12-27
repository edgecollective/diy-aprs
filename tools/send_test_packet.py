#!/usr/bin/env python3
"""Send one APRS status packet through the Heltec KISS TNC. This keys the radio."""
import argparse, re, sys, time

FEND, FESC, TFEND, TFESC = 0xC0, 0xDB, 0xDC, 0xDD


def address(call, last):
    m = re.fullmatch(r"([A-Z0-9]{1,6})(?:-(\d{1,2}))?", call.upper())
    if not m or int(m[2] or 0) > 15:
        sys.exit(f"Not a valid callsign: {call}")
    return bytes(ord(c) << 1 for c in m[1].ljust(6)) + bytes([0x60 | int(m[2] or 0) << 1 | last])


def kiss_frame(source, text):
    # No digipeater path, so other stations will not repeat the test
    ax25 = address("APZTST", 0) + address(source, 1) + b"\x03\xf0>" + text.encode("ascii")
    body = ax25.replace(bytes([FESC]), bytes([FESC, TFESC])).replace(bytes([FEND]), bytes([FESC, TFEND]))
    return bytes([FEND, 0]) + body + bytes([FEND])


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("callsign", help="your callsign, for example N0CALL-1")
    p.add_argument("--port", default="/dev/ttyUSB0")
    p.add_argument("--text", default="Heltec TNC test")
    p.add_argument("--dry-run", action="store_true", help="print the frame, send nothing")
    a = p.parse_args()
    if a.callsign.upper().split("-")[0] in ("NOCALL", "N0CALL", "MYCALL") and not a.dry_run:
        sys.exit("Use your own callsign.")
    if len(a.text) > 60 or not a.text.isascii() or not a.text.isprintable():
        sys.exit("Text must be plain ASCII, 60 characters or fewer.")
    frame = kiss_frame(a.callsign, a.text)
    if a.dry_run:
        print(frame.hex(" "))
        return
    import serial
    if input(f"This will transmit as {a.callsign.upper()}. Low power, dummy load on? [y/N] ").lower() != "y":
        sys.exit("Nothing sent.")
    s = serial.Serial()
    s.port, s.baudrate, s.timeout = a.port, 115200, 1
    s.dtr = s.rts = False  # avoid resetting the board
    s.open()
    time.sleep(1)
    s.write(frame)
    s.flush()
    time.sleep(0.5)
    s.close()
    print("Sent to the TNC. The radio should key within about 3 seconds.")


if __name__ == "__main__":
    main()
