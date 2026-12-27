#pragma once
// Builds the AX.25 frame for the button-triggered test packet: a status
// report with no digipeater path, so other stations do not repeat it.
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static_assert(sizeof(TEST_TX_CALL) >= 4 && sizeof(TEST_TX_CALL) <= 7,
              "Set APRS_CALL to your own callsign, without an SSID");

static inline void testPacketAddress(uint8_t *out, const char *call, uint8_t ssid, bool last)
{
    size_t n = strlen(call);
    for (size_t i = 0; i < 6; i++)
        out[i] = (uint8_t)((i < n ? call[i] : ' ') << 1);
    out[6] = (uint8_t)(0x60 | (ssid << 1) | (last ? 1 : 0));
}

// Returns the frame length. buf must hold at least 80 bytes.
static inline uint16_t buildTestPacket(uint8_t *buf, const char *call, unsigned number)
{
    testPacketAddress(buf, "APZTST", 0, false);
    testPacketAddress(buf + 7, call, 0, true);
    buf[14] = 0x03; // UI frame
    buf[15] = 0xF0; // no layer 3
    int n = snprintf((char *)buf + 16, 60, ">Heltec TNC test %u", number);
    return (uint16_t)(16 + n);
}
