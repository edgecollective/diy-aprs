#pragma once
// Builds the AX.25 frame for the button-triggered test packet.
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

static_assert(sizeof(TEST_TX_CALL) >= 4 && sizeof(TEST_TX_CALL) <= 7,
              "Set APRS_CALL to your own callsign, without an SSID");
#ifdef TEST_TX_POSITION
static_assert(sizeof(TEST_TX_POSITION) == 1 || sizeof(TEST_TX_POSITION) == 20,
              "APRS_POSITION must look like 4200.00N/07100.00W-");
#endif

static inline void testPacketAddress(uint8_t *out, const char *call, uint8_t ssid, bool last)
{
    size_t n = strlen(call);
    for (size_t i = 0; i < 6; i++)
        out[i] = (uint8_t)((i < n ? call[i] : ' ') << 1);
    out[6] = (uint8_t)(0x60 | (ssid << 1) | (last ? 1 : 0));
}

#ifndef TEST_TX_TEXT
#define TEST_TX_TEXT "Heltec TNC test"
#endif
// APRS allows 43 characters after a position; leave 7 for the packet number
static_assert(sizeof(TEST_TX_TEXT) <= 37, "TEST_TX_TEXT is limited to 36 characters");

// Writes an APRS position such as 4200.00N/07100.00W> (20 bytes with the null)
static inline void formatAprsPosition(char *out, size_t size, double lat, double lng, char symbol)
{
    // Whole hundredths of a minute, so rounding never gives 60.00 minutes
    unsigned a = (unsigned)lround(fabs(lat) * 6000), o = (unsigned)lround(fabs(lng) * 6000);
    snprintf(out, size, "%02u%02u.%02u%c/%03u%02u.%02u%c%c",
             a / 6000, a % 6000 / 100, a % 100, lat < 0 ? 'S' : 'N',
             o / 6000, o % 6000 / 100, o % 100, lng < 0 ? 'W' : 'E', symbol);
}

// position is an APRS position with symbol, or NULL to send a status report.
// Returns the frame length. buf must hold at least 120 bytes.
static inline uint16_t buildTestPacket(uint8_t *buf, const char *call, const char *position, unsigned number)
{
    testPacketAddress(buf, "APZTST", 0, false);
    // A position is repeated by digipeaters so it can reach a gateway. A status
    // report has no path, so other stations do not repeat it.
    testPacketAddress(buf + 7, call, 0, position == NULL);
    size_t h = 14;
    if (position)
    {
        testPacketAddress(buf + 14, "WIDE1", 1, false);
        testPacketAddress(buf + 21, "WIDE2", 1, true);
        h = 28;
    }
    buf[h] = 0x03;     // UI frame
    buf[h + 1] = 0xF0; // no layer 3
    int n = snprintf((char *)buf + h + 2, 80, "%s%s" TEST_TX_TEXT " %u", position ? "!" : ">", position ? position : "", number);
    return (uint16_t)(h + 2 + n);
}
