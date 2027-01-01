/*
 * As trapcost, of the Tips: FrmHelp of a short string, one of a few lines
 * and one that scrolls, over an empty screen and over a form, Done tapped
 * while the dialog is still being drawn, so the whole of it is timed; and
 * tapped long after, so that its leaving is. In twentieths of a second, for
 * the pen is looked at every other tick.
 */

#include "probe.h"

static UInt32 before;

static void help(const Char *name, UInt16 id, const Char *tap)
{
    EventType e;

    before = TimGetTicks();
    while (TimGetTicks() == before)
        ;
    before = TimGetTicks();
    probe("pen", tap, "20");
    FrmHelp(id);
    probeNumber(probeResult, (Int32)((TimGetTicks() - before) / 5));
    probe("twentieths", name, probeResult);
    do
        EvtGetEvent(&e, 20);
    while (e.eType != nilEvent);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormPtr form;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    help("short, over nothing", 1001, "tap 20 150 after 50");
    help("lines, over nothing", 1002, "tap 20 150 after 50");
    help("long, over nothing", 1003, "tap 20 150 after 50");
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    help("short, over a form", 1001, "tap 20 150 after 50");
    help("lines, over a form", 1002, "tap 20 150 after 50");
    help("long, over a form", 1003, "tap 20 150 after 50");
    help("short, left late", 1001, "tap 20 150 after 1000");
    help("long, left late", 1003, "tap 20 150 after 1000");
    probeEnd();
    return 0;
}
