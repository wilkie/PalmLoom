/*
 * As trapcost, of characters typed into fields: of one line and of many,
 * underlined and not, each with the focus; one by one at the text's end,
 * and before the ten that are there, FldHandleEvent of the key alone.
 */

#include "probe.h"

#define KEYS 10
#define TIMES 6

static void typed(FormPtr form, UInt16 id, const Char *name, Boolean inside)
{
    FieldPtr field = FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
    EventType e;
    UInt32 before, ticks = 0;
    UInt16 i, j;
    Char args[48];

    FrmSetFocus(form, FrmGetObjectIndex(form, id));
    MemSet(&e, sizeof(e), 0);
    e.eType = keyDownEvent;
    e.data.keyDown.chr = 'n';
    for (j = 0; j < TIMES; j++) {
        FldDelete(field, 0, FldGetTextLength(field));
        if (inside) {
            FldInsert(field, "nnnnnnnnnn", 10);
            FldSetInsPtPosition(field, 0);
        }
        before = TimGetTicks();
        while (TimGetTicks() == before)
            ;
        before = TimGetTicks();
        for (i = 0; i < KEYS; i++)
            FldHandleEvent(field, &e);
        ticks += TimGetTicks() - before;
    }
    probeNumber(probeResult, (Int32)ticks);
    StrCopy(args, name);
    StrCat(args, inside ? ", before ten" : ", at the end");
    probe("ticks", args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const Char *const names[4] = {"a line", "a line underlined", "lines", "lines underlined"};
    FormPtr form;
    UInt16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    for (i = 0; i < 4; i++) {
        typed(form, 1100 + i, names[i], false);
        typed(form, 1100 + i, names[i], true);
    }
    probeEnd();
    return 0;
}
