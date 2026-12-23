/*
 * As listzero, each list's attributes, current item, top item and count
 * after it is set up and after the form is drawn; and a fourth case: of
 * no items, LstSetHeight(0) first and LstSetListChoices after.
 */

#include "probe.h"

static void fields(const Char *when, const Char *which, ListPtr list)
{
    Char args[32];
    UInt16 *words = (UInt16 *)list;

    StrPrintF(args, "%s, %s", which, when);
    StrPrintF(probeResult, "attr %x items %d current %d top %d", words[5], words[8], (Int16)words[9], (Int16)words[10]);
    probe("list", args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormPtr form;
    ListPtr a, b, c;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    a = (ListPtr)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 2));
    b = (ListPtr)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 3));
    c = (ListPtr)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 4));
    fields("first", "a", a);
    LstSetHeight(a, 0);
    LstSetListChoices(b, 0, 0);
    LstSetHeight(c, 0);
    fields("height 0", "c", c);
    LstSetListChoices(c, 0, 0);
    fields("set", "a", a);
    fields("set", "b", b);
    fields("set", "c", c);
    FrmDrawForm(form);
    fields("drawn", "a", a);
    fields("drawn", "b", b);
    fields("drawn", "c", c);
    probeEnd();
    return 0;
}
