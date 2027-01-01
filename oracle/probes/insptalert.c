/*
 * The insertion point after an alert, a dialog and FrmActiveState, moved
 * before to the field without the focus by text inserted there, or by
 * InsPtSetLocation: in the field that has the focus again, or where it
 * was. Timezone, which fills five fields every second, shows it.
 */

#include "probe.h"
#include "picture.h"

static FormType *form;

static void where(const Char *args)
{
    Int16 x, y;
    Char *p;

    InsPtGetLocation(&x, &y);
    p = probeNumber(probeResult, x);
    *p++ = ' ';
    p = probeNumber(p, y);
    *p++ = ' ';
    probeNumber(p, InsPtEnabled());
    probe("inspt", args, probeResult);
}

static void events(void)
{
    EventType event;

    do {
        EvtGetEvent(&event, 0);
        SysHandleEvent(&event);
    } while (event.eType != nilEvent);
}

static void insert(UInt16 id, Char *text)
{
    FldInsert(FrmGetObjectPtr(form, FrmGetObjectIndex(form, id)), text, StrLen(text));
}

static void over(UInt16 how)
{
    FormActiveStateType state;
    FormType *dialog;

    if (how == 0) {
        probe("pen", "tap 20 147 after 1000", "200");
        FrmAlert(1100);
    } else if (how == 1) {
        dialog = FrmInitForm(1200);
        probe("pen", "tap 78 146 after 1000", "200");
        FrmDoDialog(dialog);
        FrmDeleteForm(dialog);
    } else {
        FrmActiveState(&state, true);
        if (how == 2)
            FrmSetActiveForm(NULL);
        FrmActiveState(&state, false);
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const Char *names[] = { "alert", "dialog", "state, none active", "state" };
    UInt16 how;
    Char args[40];

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    FrmSetFocus(form, FrmGetObjectIndex(form, 1001));
    insert(1001, "ab");
    events();
    where("focus");
    for (how = 0; how < 4; how++) {
        insert(1002, "x");
        StrCopy(args, names[how]);
        StrCat(args, ", inserted");
        where(args);
        over(how);
        StrCopy(args, names[how]);
        StrCat(args, ", after");
        where(args);
        picture(args);
        events();
        InsPtSetLocation(100, 70);
        over(how);
        StrCopy(args, names[how]);
        StrCat(args, ", placed");
        where(args);
        picture(args);
        events();
    }
    FrmSetFocus(form, noFocus);
    InsPtEnable(true);
    InsPtSetLocation(100, 70);
    for (how = 0; how < 2; how++) {
        over(how);
        StrCopy(args, names[how]);
        StrCat(args, ", no focus");
        where(args);
        events();
    }
    probeEnd();
    return 0;
}
