/*
 * WinSaveBits' bits put back under a clip that cuts them on the left, the
 * right, above, below or to nothing, and at points off the screen's edges:
 * of a part of the screen that compresses and of one that does not. And
 * WinCopyRectangle of a part of a window of saved bits, from its corner
 * and from past it. The fatal errors are caught; after each the screen by
 * hash (picture.h).
 */

#include "probe.h"
#include "picture.h"
#include "alerts.h"

static RectangleType boxed;
static UInt16 step;

static RectangleType *box(Coord x, Coord y, Coord w, Coord h)
{
    boxed.topLeft.x = x;
    boxed.topLeft.y = y;
    boxed.extent.x = w;
    boxed.extent.y = h;
    return &boxed;
}

/* What is saved: plain, or a pattern that no line of has twice. */
static WinHandle kept(Boolean plain)
{
    UInt16 error, i;
    UInt32 mix = 0x12345678;

    WinResetClip();
    WinEraseWindow();
    if (plain)
        WinDrawRectangle(box(20, 20, 30, 20), 0);
    else
        for (i = 0; i < 700; i++) {
            mix = mix * 1103515245 + 12345;
            WinDrawLine((Coord)(16 + (mix >> 16) % 48), (Coord)(16 + (mix >> 24) % 32),
                (Coord)(16 + (mix >> 16) % 48), (Coord)(16 + (mix >> 24) % 32));
        }
    return WinSaveBits(box(16, 16, 48, 32), &error);
}

static void restored(Boolean plain, const Char *what, Coord cx, Coord cy, Coord cw, Coord ch, Coord x, Coord y)
{
    static WinHandle bits;
    Char name[32];

    bits = kept(plain);
    WinSetClip(box(cx, cy, cw, ch));
    ALERTS("WinRestoreBits", what, (WinRestoreBits(bits, x, y), bits = 0, 0));
    if (bits)
        WinDeleteWindow(bits, false);
    WinResetClip();
    StrPrintF(name, "%d %s", step++, what);
    picture(name);
}

static void copied(Boolean plain, Coord x, Coord y, Coord w, Coord h)
{
    WinHandle bits = kept(plain);
    Char name[32];

    StrPrintF(name, "%d copied", step++);
    ALERTS("WinCopyRectangle", name, (WinCopyRectangle(bits, 0, box(x, y, w, h), 80, 80, winPaint), 0));
    picture(name);
    WinDeleteWindow(bits, false);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 plain;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    alertsOpen();
    for (plain = 0; plain < 2; plain++) {
        restored(plain, "whole", 0, 0, 160, 160, 80, 80);
        restored(plain, "left", 90, 0, 70, 160, 80, 80);
        restored(plain, "above", 0, 90, 160, 70, 80, 80);
        restored(plain, "right", 0, 0, 100, 160, 80, 80);
        restored(plain, "below", 0, 0, 160, 100, 80, 80);
        restored(plain, "nothing", 0, 0, 50, 50, 80, 80);
        restored(plain, "off left", 0, 0, 160, 160, -10, 80);
        restored(plain, "off above", 0, 0, 160, 160, 80, -10);
        restored(plain, "off right", 0, 0, 160, 160, 140, 80);
        copied(plain, 0, 0, 48, 32);
        copied(plain, 0, 0, 20, 10);
        copied(plain, 5, 0, 20, 10);
        copied(plain, 0, 5, 20, 10);
        copied(plain, -5, -5, 20, 10);
    }
    alertsClose();
    probeEnd();
    return 0;
}
