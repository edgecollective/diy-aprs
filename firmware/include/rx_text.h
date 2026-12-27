#pragma once
// Pulls the readable parts out of a received packet in TNC2 text form
// (CALL>DEST,PATH:info) for a small screen.
#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

struct RxText
{
    char from[12]; // sender
    char via[12];  // last digipeater that repeated it, empty if heard directly
    char text[90]; // comment, message or status text
};

// Copies printable characters only, so binary fields cannot garble the screen
static inline void rxCopy(char *out, size_t size, const char *in, size_t len)
{
    size_t n = 0;
    for (size_t i = 0; i < len && n + 1 < size; i++)
        if (in[i] >= 32 && in[i] < 127 && !(n == 0 && in[i] == ' '))
            out[n++] = in[i];
    while (n > 0 && out[n - 1] == ' ')
        n--;
    out[n] = 0;
}

static inline bool rxIsAlias(const char *s)
{
    return !strncmp(s, "WIDE", 4) || !strncmp(s, "TRACE", 5) || !strncmp(s, "RELAY", 5);
}

// Length of a position at p: plain 19 characters, compressed 13, plus any
// 7-character course/speed or antenna field after a plain one
static inline size_t rxPositionLength(const char *p, size_t len)
{
    if (len < 1 || !(isdigit((unsigned char)p[0]) || p[0] == ' '))
        return len < 13 ? len : 13;
    if (len < 19)
        return len;
    if (len >= 26 && p[18] != '_' && ((isdigit((unsigned char)p[19]) && p[22] == '/') || !strncmp(p + 19, "PHG", 3)))
        return 26;
    return 19;
}

static inline bool rxExtract(const char *packet, RxText *r, int depth = 0)
{
    memset(r, 0, sizeof(*r));
    const char *gt = strchr(packet, '>');
    const char *colon = gt ? strchr(gt, ':') : NULL;
    if (!colon || gt == packet)
        return false;

    const char *p = colon + 1;
    size_t len = strlen(p);
    if (*p == '}' && depth == 0 && rxExtract(p + 1, r, 1)) // relayed from another network
        return true;

    memset(r, 0, sizeof(*r));
    rxCopy(r->from, sizeof(r->from), packet, gt - packet);

    // The last entry marked * repeated it. If that is only an alias such as
    // WIDE1, the callsign is the entry before it.
    const char *star = NULL;
    for (const char *q = gt; q < colon; q++)
        if (*q == '*')
            star = q;
    if (star)
    {
        const char *b = star;
        while (b > gt && b[-1] != ',' && b[-1] != '>')
            b--;
        const char *e = star;
        if (rxIsAlias(b) && b - 1 > gt)
        {
            const char *pe = b - 1, *pb = pe;
            while (pb > gt && pb[-1] != ',' && pb[-1] != '>')
                pb--;
            if (pb[-1] == ',' && !rxIsAlias(pb)) // not the destination
            {
                b = pb;
                e = pe;
                if (e > b && e[-1] == '*')
                    e--;
            }
        }
        rxCopy(r->via, sizeof(r->via), b, e - b);
    }

    char prefix[16] = "";
    size_t skip = 0;
    switch (*p)
    {
    case '!':
    case '=':
        skip = 1;
        skip += rxPositionLength(p + skip, len - skip);
        break;
    case '/':
    case '@':
        skip = len < 8 ? len : 8;
        skip += rxPositionLength(p + skip, len - skip);
        break;
    case ';': // object: 9-character name, * or _, 7-character time, position
        if (len > 18)
        {
            rxCopy(prefix, 10, p + 1, 9);
            strcat(prefix, ": ");
            skip = 18 + rxPositionLength(p + 18, len - 18);
        }
        break;
    case ')': // item: name of 3 to 9 characters, ! or _, position
        for (size_t i = 4; i < 11 && i < len; i++)
            if (p[i] == '!' || p[i] == '_')
            {
                rxCopy(prefix, 10, p + 1, i - 1);
                strcat(prefix, ": ");
                skip = i + 1 + rxPositionLength(p + i + 1, len - i - 1);
                break;
            }
        break;
    case ':': // message: 9-character addressee
        if (len > 11 && p[10] == ':')
        {
            rxCopy(prefix, 10, p + 1, 9);
            strcat(prefix, "< ");
            skip = 11;
            const char *id = strrchr(p + 11, '{');
            if (id && strlen(id) <= 8)
                len = id - p;
        }
        break;
    case '>': // status, sometimes with a 7-character time
        skip = (len >= 8 && p[7] == 'z' && isdigit((unsigned char)p[1])) ? 8 : 1;
        break;
    case '`':
    case '\'': // Mic-E: 8 binary bytes, then type and altitude codes
        skip = len < 9 ? len : 9;
        if (skip < len && strchr("`'>]", p[skip]))
            skip++;
        if (len >= skip + 4 && p[skip + 3] == '}')
            skip += 4;
        break;
    }
    if (skip > len)
        skip = len;
    char body[90];
    rxCopy(body, sizeof(body), p + skip, len - skip);
    snprintf(r->text, sizeof(r->text), "%s%.*s", prefix, (int)(sizeof(r->text) - 1 - strlen(prefix)), body);
    return true;
}

// Short age such as 5s, 12m, 3h
static inline void rxAge(char *out, size_t size, uint32_t seconds)
{
    if (seconds < 60)
        snprintf(out, size, "%us", (unsigned)seconds);
    else if (seconds < 3600)
        snprintf(out, size, "%um", (unsigned)(seconds / 60));
    else
        snprintf(out, size, "%uh", (unsigned)(seconds / 3600));
}
