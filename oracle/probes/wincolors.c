/*
 * What 0xA304, WinSetColors in Palm OS 3.5, changes of drawing on 3.0, as
 * ChessGenius calls it before drawing its board at two bits a pixel: the
 * display set to two bits, and for each colour given, as the foreground
 * the bytes of the display's first row, as gray reads them: what
 * WinDrawRectangle of 8 by 1 leaves with it the foreground, and
 * WinEraseRectangle with it the background; WinDrawLine of 8 with it the
 * foreground; and a bitmap of one bit, its first 8 pixels set, with it
 * the foreground and the colour three on the background; then the same
 * at one bit. Each colour is RGBColorType, its index then red,
 * green and blue.
 */

#define ALLOW_ACCESS_TO_INTERNALS_OF_WINDOWS
#include "probe.h"

typedef struct { UInt8 index, r, g, b; } Colour;

void TrapA304(const Colour *newFore, Colour *oldFore, const Colour *newBack, Colour *oldBack) SYS_TRAP(0xA304);

#define COLOURS 10

static Colour colours[COLOURS];

static void fill(void)
{
    static const UInt8 values[COLOURS * 4] = {
        0, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0, 0x80, 0x80, 0x80, 0, 0x55, 0x55, 0x55,
        0, 0xAA, 0xAA, 0xAA, 1, 0, 0, 0, 2, 0, 0, 0, 3, 0xFF, 0xFF, 0xFF,
        1, 0xFF, 0xFF, 0xFF, 0, 0xFF, 0, 0,
    };
    Int16 i;

    for (i = 0; i < COLOURS; i++) {
        colours[i].index = values[i * 4];
        colours[i].r = values[i * 4 + 1];
        colours[i].g = values[i * 4 + 2];
        colours[i].b = values[i * 4 + 3];
    }
}

static void row(const Char *what, Int16 depth, Int16 i, const UInt8 *bytes, UInt16 n)
{
    Char args[32];

    args[0] = (Char)('0' + depth);
    StrCopy(args + 1, " bits ");
    probeHex(args + 7, (const UInt8 *)&colours[i], 4);
    probeHex(probeResult, bytes, n);
    probe(what, args, probeResult);
}

static void colourRun(UInt32 depth)
{
    WindowType *w;
    UInt8 *screen;
    Int16 rowBytes, i;
    RectangleType r;
    Colour black = {0, 0, 0, 0}, white = {0, 0xFF, 0xFF, 0xFF};
    /* A bitmap of one bit, 16 by 1: its first eight pixels set. */
    static const UInt8 bitmap[16 + 2] = {
        0, 16, 0, 1, 0, 2, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0x00};

    WinScreenMode(winScreenModeSet, 0, 0, &depth, 0);
    w = (WindowType *)WinGetDisplayWindow();
    screen = (UInt8 *)w->displayAddrV20;
    rowBytes = (Int16)(160 * depth / 8);
    for (i = 0; i < COLOURS; i++) {
        r.topLeft.x = 0; r.topLeft.y = 0; r.extent.x = 16; r.extent.y = 1;
        TrapA304(&black, 0, &white, 0);
        WinEraseRectangle(&r, 0);
        TrapA304(&colours[i], 0, &white, 0);
        r.extent.x = 8;
        WinDrawRectangle(&r, 0);
        row("drawn", (Int16)depth, i, screen, (UInt16)(16 * depth / 8));
        TrapA304(&black, 0, &white, 0);
        WinDrawRectangle(&r, 0);
        TrapA304(&black, 0, &colours[i], 0);
        WinEraseRectangle(&r, 0);
        row("erased", (Int16)depth, i, screen, (UInt16)(16 * depth / 8));
        TrapA304(&black, 0, &white, 0);
        r.extent.x = 16;
        WinEraseRectangle(&r, 0);
        TrapA304(&colours[i], 0, &black, 0);
        WinDrawLine(0, 0, 7, 0);
        row("line", (Int16)depth, i, screen, (UInt16)(16 * depth / 8));
        TrapA304(&black, 0, &white, 0);
        WinEraseRectangle(&r, 0);
        TrapA304(&colours[i], 0, &colours[(i + 3) % COLOURS], 0);
        WinDrawBitmap((BitmapPtr)bitmap, 0, 0);
        row("bitmap", (Int16)depth, i, screen, (UInt16)(16 * depth / 8));
    }
    (void)rowBytes;
    TrapA304(&black, 0, &white, 0);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    fill();
    colourRun(2);
    colourRun(1);
    probeEnd();
    return 0;
}
