/*
 * WinSaveBits of rectangles reaching beyond the screen, as a form's
 * frame does: on a blank screen, the whole screen, 161 by 161, 161 by
 * 161 and its frame of two (-2,-2 165 by 165), 80 by 80 at 100,100, and
 * 100 by 40 a line or a column beyond the top or the left, and reaching
 * beyond the bottom and the right, 160 by 40 a line beyond the top, and
 * 100 by 40 a byte beyond the left.
 * Each saved and restored 25 times, and saved and deleted 25 times, each
 * timed, the saves that fail counted, and one saved window's width,
 * height and bounds. Then FrmDrawForm of three modal forms saving
 * behind, of a title alone: 161 by 161 at 0,0 as Maze Madness's, the
 * screen within its frame (2,2 156 by 156), and 100 by 30; each made,
 * drawn and erased ten times, the drawing alone timed, and the size of
 * the window it saves the screen behind it in.
 */

#include "probe.h"

#define PAIRS 25

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void wait(void)
{
    UInt32 before = TimGetTicks();

    while (TimGetTicks() == before)
        ;
}

static void measure(const Char *name, Coord x, Coord y, Coord width, Coord height)
{
    RectangleType r;
    WinHandle saved;
    WindowType *w;
    UInt16 error;
    Int16 i;
    UInt32 before, failed = 0;
    Char *p;

    RctSetRectangle(&r, x, y, width, height);
    saved = WinSaveBits(&r, &error);
    number("saved", name, saved != 0);
    if (saved) {
        w = (WindowType *)saved;
        number("width", name, w->displayWidthV20);
        number("height", name, w->displayHeightV20);
        p = probeNumber(probeResult, w->windowBounds.topLeft.x);
        *p++ = ' ';
        p = probeNumber(p, w->windowBounds.topLeft.y);
        *p++ = ' ';
        p = probeNumber(p, w->windowBounds.extent.x);
        *p++ = ' ';
        probeNumber(p, w->windowBounds.extent.y);
        probe("bounds", name, probeResult);
        WinDeleteWindow(saved, false);
    }
    wait();
    before = TimGetTicks();
    for (i = 0; i < PAIRS; i++) {
        saved = WinSaveBits(&r, &error);
        if (saved)
            WinRestoreBits(saved, x, y);
        else
            failed++;
    }
    number("saved and restored, 25", name, (Int32)(TimGetTicks() - before));
    wait();
    before = TimGetTicks();
    for (i = 0; i < PAIRS; i++) {
        saved = WinSaveBits(&r, &error);
        if (saved)
            WinDeleteWindow(saved, false);
        else
            failed++;
    }
    number("saved and deleted, 25", name, (Int32)(TimGetTicks() - before));
    number("failed", name, (Int32)failed);
}

static void drawn(UInt16 id, const Char *name)
{
    FormType *form;
    Int16 i;
    UInt32 before, total = 0;

    for (i = 0; i < 10; i++) {
        form = FrmInitForm(id);
        FrmSetActiveForm(form);
        wait();
        before = TimGetTicks();
        FrmDrawForm(form);
        total += TimGetTicks() - before;
        if (i == 0 && form->bitsBehindForm) {
            WindowType *w = (WindowType *)form->bitsBehindForm;

            number("behind, width", name, w->displayWidthV20);
            number("behind, height", name, w->displayHeightV20);
        }
        FrmEraseForm(form);
        FrmDeleteForm(form);
    }
    number("FrmDrawForm, 10", name, (Int32)total);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    RectangleType all;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    RctSetRectangle(&all, 0, 0, 160, 160);
    WinEraseRectangle(&all, 0);
    measure("the screen", 0, 0, 160, 160);
    measure("161 by 161", 0, 0, 161, 161);
    measure("its frame of two", -2, -2, 165, 165);
    measure("80 by 80 at 100,100", 100, 100, 80, 80);
    measure("100 by 40 at -1,0", -1, 0, 100, 40);
    measure("100 by 40 at 0,-1", 0, -1, 100, 40);
    measure("100 by 40 at 0,130", 0, 130, 100, 40);
    measure("40 by 100 at 130,0", 130, 0, 40, 100);
    measure("160 by 40 at 0,-1", 0, -1, 160, 40);
    measure("100 by 40 at -8,0", -8, 0, 100, 40);
    drawn(1000, "161 by 161");
    drawn(1100, "2,2 156 by 156");
    drawn(1200, "100 by 30");
    WinEraseRectangle(&all, 0);

    probeEnd();
    return 0;
}
