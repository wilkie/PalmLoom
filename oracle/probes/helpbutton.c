/*
 * Date Book's button pressed while a dialog of the system's waits inside
 * a call: the Tips, Graffiti Help and Edit Categories, of Memo Pad's
 * database. Pictured after each, with what the call answers, how long it
 * took and the events after. The form and texts are in helpbutton.rcp.
 */

#include "probe.h"
#include "picture.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static UInt32 began;

static void press(void)
{
    probe("button", "press 1 after 1500", "200");
    began = TimGetTicks();
}

static void left(const Char *name)
{
    UInt32 took = TimGetTicks() - began;
    EventType e;

    picture(name);
    number("half seconds", name, (Int32)((took + 25) / 50));
    began = TimGetTicks();
    while (TimGetTicks() < began + 100) {
        EvtGetEvent(&e, 10);
        if (e.eType == nilEvent)
            continue;
        number("event", name, e.eType * 1000L + (e.eType == keyDownEvent ? e.data.keyDown.chr : 0));
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;
    DmOpenRef db;
    UInt16 category = 1;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);

    press();
    FrmHelp(1712);
    left("tips");
    press();
    SysGraffitiReferenceDialog(referenceDefault);
    left("graffiti");
    db = DmOpenDatabase(0, DmFindDatabase(0, "MemoDB"), dmModeReadWrite);
    press();
    number("CategoryEdit", "", CategoryEdit(db, &category, 1713, 1));
    number("category", "", category);
    left("categories");
    DmCloseDatabase(db);
    probeEnd();
    return 0;
}
