/*
 * As trapcost, of FrmShowObject and FrmHideObject of each kind of object
 * of a form shown: a label short, long and of two lines, a field empty and
 * with text, a list, a bitmap and a push button; each hidden and shown by
 * turns, and hidden and shown again when it is so already.
 */

#include "probe.h"

static UInt32 before;
static FormPtr form;

static void start(void)
{
    before = TimGetTicks();
    while (TimGetTicks() == before)
        ;
    before = TimGetTicks();
}

static void report(const Char *what, const Char *name)
{
    Char args[48];

    probeNumber(probeResult, (Int32)(TimGetTicks() - before));
    StrCopy(args, what);
    StrCat(args, name);
    probe("ticks", args, probeResult);
}

static void object(const Char *name, UInt16 index)
{
    UInt16 i;

    start();
    for (i = 0; i < 20; i++) {
        FrmHideObject(form, index);
        FrmShowObject(form, index);
    }
    report("by turns, 20, ", name);
    start();
    for (i = 0; i < 30; i++)
        FrmShowObject(form, index);
    report("shown already, 30, ", name);
    FrmHideObject(form, index);
    start();
    for (i = 0; i < 50; i++)
        FrmHideObject(form, index);
    report("hidden already, 50, ", name);
    FrmShowObject(form, index);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    MemHandle h;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    h = MemHandleNew(20);
    StrCopy(MemHandleLock(h), "What is in it");
    MemHandleUnlock(h);
    FldSetTextHandle(FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1104)), h);
    FrmDrawForm(form);
    object("a label", 1);
    object("a long label", 2);
    object("two lines", 3);
    object("a field", 4);
    object("a field's text", 5);
    object("a list", 6);
    object("a bitmap", 7);
    object("a push button", 8);
    probeEnd();
    return 0;
}
