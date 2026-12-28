/*
 * As trapcost, of what a program that draws its own text calls, as Mail
 * does its message: FntLineWidth and FntWordWrap of letters, spaces and
 * tabs, to the text's end and to the width, FntWordWrapReverseNLines of
 * one line and of three, WinInvertRectangle of several sizes, and
 * SclSetScrollBar of a bar moved each time and of one left as it is.
 */

#include "probe.h"

static UInt32 before;

static void start(void)
{
    before = TimGetTicks();
    while (TimGetTicks() == before)
        ;
    before = TimGetTicks();
}

static void report(const Char *name)
{
    probeNumber(probeResult, (Int32)(TimGetTicks() - before));
    probe("ticks", name, probeResult);
}

static void width(const Char *name, const Char *text, UInt16 length)
{
    Int16 i;

    start();
    for (i = 0; i < 4000; i++)
        FntLineWidth(text, length);
    report(name);
}

static void wrap(const Char *name, const Char *text, UInt16 most)
{
    Int16 i;

    start();
    for (i = 0; i < 4000; i++)
        FntWordWrap(text, most);
    report(name);
}

static void back(const Char *name, const Char *text, UInt16 from, UInt16 count)
{
    Int16 i;
    UInt16 lines, position;

    start();
    for (i = 0; i < 1000; i++) {
        lines = count;
        position = from;
        FntWordWrapReverseNLines(text, 150, &lines, &position);
    }
    report(name);
}

static void invert(const Char *name, Coord x, Coord y, Coord wide, Coord high)
{
    RectangleType r;
    Int16 i;

    RctSetRectangle(&r, x, y, wide, high);
    start();
    for (i = 0; i < 1000; i++)
        WinInvertRectangle(&r, 0);
    report(name);
}

static void scroll(const Char *name, UInt16 id, Int16 by)
{
    FormType *form = FrmGetActiveForm();
    ScrollBarType *bar = FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
    Int16 i;

    SclSetScrollBar(bar, 5, 0, 30, 10);
    start();
    for (i = 0; i < 200; i++)
        SclSetScrollBar(bar, (i & 1) ? 5 : 5 + by, 0, 30, 10);
    report(name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const Char letters[] = "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa";
    static const Char spaces[] = "                                        ";
    static const Char tabs[] = "\t\t\t\t\t\t\t\t\t\t";
    static const Char lines[] =
        "messages from your desktop inbox will appear right here. Read, "
        "reply, forward, delete, or create new messages. The next time you "
        "synchronize, all those actions will be reflected both here and on "
        "your desktop e-mail system.\nAnd a last line after it.";
    FormType *form;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    form = FrmInitForm(1900);
    FrmSetActiveForm(form);
    FrmDrawForm(form);

    width("line width, no characters", letters, 0);
    width("line width, 10 letters", letters, 10);
    width("line width, 40 letters", letters, 40);
    width("line width, 10 tabs", tabs, 10);
    wrap("wrap, no characters", letters + 40, 150);
    wrap("wrap, 10 letters", letters + 30, 1000);
    wrap("wrap, 40 letters", letters, 1000);
    wrap("wrap, 10 spaces", spaces + 30, 1000);
    wrap("wrap, 40 spaces", spaces, 1000);
    wrap("wrap, 10 tabs", tabs, 1000);
    wrap("wrap, a line of words", lines, 150);
    wrap("wrap, letters cut at the width", letters, 100);
    back("back a line, 1000", lines, 100, 1);
    back("back three lines, 1000", lines, 180, 3);
    invert("invert 16 by 1", 0, 100, 16, 1);
    invert("invert 16 by 40", 0, 100, 16, 40);
    invert("invert 150 by 11", 0, 100, 150, 11);
    invert("invert 150 by 40", 0, 100, 150, 40);
    invert("invert 37 by 11, at 5", 5, 100, 37, 11);
    invert("invert 10 by 11, at 3", 3, 100, 10, 11);
    scroll("scroll bar as it is, 200", 1901, 0);
    scroll("scroll bar moved, 200", 1901, 3);
    scroll("scroll bar moved, short, 200", 1902, 3);
    FrmEraseForm(form);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
