/*
 * Scroll bars drawn: SclSetScrollBar of values, ranges and pages, on a bar
 * as tall as Memo Pad's and a shorter one, each pictured, with what
 * SclGetScrollBar says after and the bar's own words; and the symbol
 * fonts' first characters drawn, to compare with the arrows.
 */

#include "probe.h"
#include "picture.h"

static ScrollBarType *bar(UInt16 id)
{
    FormType *form = FrmGetActiveForm();

    return FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
}

static void set(UInt16 id, Int16 value, Int16 min, Int16 max, Int16 page)
{
    Char args[48], *p;
    Int16 v, n, x, g;

    p = probeNumber(args, id);
    *p++ = ' ';
    p = probeNumber(p, value);
    *p++ = ' ';
    p = probeNumber(p, min);
    *p++ = ' ';
    p = probeNumber(p, max);
    *p++ = ' ';
    probeNumber(p, page);
    SclSetScrollBar(bar(id), value, min, max, page);
    SclGetScrollBar(bar(id), &v, &n, &x, &g);
    p = probeNumber(probeResult, v);
    *p++ = ' ';
    p = probeNumber(p, n);
    *p++ = ' ';
    p = probeNumber(p, x);
    *p++ = ' ';
    probeNumber(p, g);
    probe("got", args, probeResult);
    probeHex(probeResult, (const UInt8 *)bar(id), 24);
    probe("bar", args, probeResult);
    picture(args);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;
    Char symbols[4] = {1, 2, 3, 4};
    FontID was;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    form = FrmInitForm(1900);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    picture("drawn");

    was = FntSetFont(symbol7Font);
    WinDrawChars(symbols, 4, 10, 140);
    FntSetFont(symbolFont);
    WinDrawChars(symbols, 4, 40, 140);
    FntSetFont(was);
    picture("symbols");
    WinEraseRectangle(&(RectangleType){{0, 130}, {100, 30}}, 0);

    set(1901, 0, 0, 10, 10);
    set(1901, 5, 0, 10, 10);
    set(1901, 10, 0, 10, 10);
    set(1901, 0, 0, 100, 10);
    set(1901, 50, 0, 100, 10);
    set(1901, 100, 0, 100, 10);
    set(1901, 0, 0, 1, 100);
    set(1901, 1, 0, 1, 100);
    set(1901, 3, 0, 7, 3);
    set(1901, 7, 0, 7, 3);
    set(1901, 0, 0, 1000, 1);
    set(1901, 500, 0, 1000, 1);
    set(1901, 2, 2, 12, 5);
    set(1901, 20, 0, 10, 10);
    set(1901, 0, 0, 0, 10);
    set(1902, 0, 0, 10, 10);
    set(1902, 10, 0, 10, 10);
    set(1902, 0, 0, 1000, 1);
    set(1902, 999, 0, 1000, 1);
    set(1902, 0, 0, 3, 50);
    set(1902, 0, 0, 0, 10);

    FrmEraseForm(form);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
