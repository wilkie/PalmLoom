/*
 * A picture of the display, as can be compared and not seen: `drawn` with
 * the CRC-32 of the display's bits, how many pixels are black, and the box
 * they are in. What a probe draws with text in it pictures the ROM's
 * glyphs, which are not to be committed (`oracle/README.md`, "Text").
 * Built with PROBE_PICTURES, the rows are recorded too: for finding what
 * differs, on one's own machine, and never to be committed.
 *
 * pictureOpen() first, after probeOpen().
 */

#ifndef PICTURE_H
#define PICTURE_H

static UInt8 *screen;
static Int16 rowBytes, rows;

static UInt32 crc32(const UInt8 *bytes, UInt16 length)
{
    UInt32 crc = 0xFFFFFFFFUL;
    UInt16 i;
    Int16 bit;

    for (i = 0; i < length; i++) {
        crc ^= bytes[i];
        for (bit = 0; bit < 8; bit++)
            crc = (crc >> 1) ^ (0xEDB88320UL & (0 - (crc & 1)));
    }
    return ~crc;
}

/* The picture on the display now, as can be compared and not seen. */
static void picture(const Char *name)
{
    Int16 x, y, count = 0, left = 999, top = 999, right = -1, bottom = -1;
    UInt32 crc;
    UInt8 hash[4];
    Char *p;

    for (y = 0; y < rows; y++)
        for (x = 0; x < rowBytes * 8; x++)
            if ((screen[y * rowBytes + x / 8] >> (7 - x % 8)) & 1) {
                count++;
                if (x < left)
                    left = x;
                if (x > right)
                    right = x;
                if (y < top)
                    top = y;
                bottom = y;
            }
    crc = crc32(screen, (UInt16)(rowBytes * rows));
    hash[0] = (UInt8)(crc >> 24);
    hash[1] = (UInt8)(crc >> 16);
    hash[2] = (UInt8)(crc >> 8);
    hash[3] = (UInt8)crc;
    p = probeHex(probeResult, hash, 4);
    *p++ = ' ';
    p = probeNumber(p, count);
    if (count) {
        *p++ = ' ';
        p = probeNumber(p, left);
        *p++ = ' ';
        p = probeNumber(p, top);
        *p++ = ' ';
        p = probeNumber(p, right);
        *p++ = ' ';
        probeNumber(p, bottom);
    }
    probe("drawn", name, probeResult);
#ifdef PROBE_PICTURES
    for (y = 0; y < rows; y++) {
        Char args[48];
        Boolean any = false;

        for (x = 0; x < rowBytes; x++)
            any |= screen[y * rowBytes + x] != 0;
        if (!any)
            continue;
        StrCopy(args, name);
        p = args + StrLen(args);
        *p++ = ' ';
        probeNumber(p, y);
        probeHex(probeResult, screen + y * rowBytes, (UInt16)rowBytes);
        probe("screen", args, probeResult);
    }
#endif
}

/* With PICTURE_LATER defined, a picture the host takes ms milliseconds from now, for while the probe
 * waits inside a call: its `drawn` record is the host's, as picture()'s
 * would be (oracle/host/record.lua). */
#ifdef PICTURE_LATER
static void pictureLater(const Char *name, Int32 ms)
{
    probeNumber(probeResult, ms);
#ifdef PROBE_PICTURES
    probe("picture rows", name, probeResult);
#else
    probe("picture", name, probeResult);
#endif
}
#endif

static void pictureOpen(void)
{
    WindowType *w = (WindowType *)WinGetDisplayWindow();

    screen = (UInt8 *)w->displayAddrV20;
    rowBytes = (Int16)((w->displayWidthV20 + 7) / 8);
    rows = w->displayHeightV20;
}

#endif
