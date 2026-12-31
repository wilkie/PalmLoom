/*
 * A field's text with tabs in it tapped: at every other column along its
 * one line, of a letter, a tab, letters, two tabs and a letter. Each: the
 * column the pen went down at, and the insertion point after. The form
 * is in tabtap.rcp.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;
    FieldType *f;
    Int16 x;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    form = FrmInitForm(1760);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    f = (FieldType *) FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1761));
    FldInsert(f, "a\tbcd\t\te", 8);
    FrmSetFocus(form, FrmGetObjectIndex(form, 1761));

    for (x = 11; x < 100; x += 3) {
        Char args[16];
        EventType e;
        Int16 quiet = 0, i, downAt = -1;

        FldSetInsPtPosition(f, 0);
        StrPrintF(args, "tap %d 26", x);
        probe("pen", args, "50");
        for (i = 0; i < 200 && quiet < 8; i++) {
            EvtGetEvent(&e, 2);
            if (e.eType == nilEvent) {
                quiet += downAt >= 0;
                continue;
            }
            if (e.eType == penDownEvent)
                downAt = e.screenX;
            FrmHandleEvent(form, &e);
        }
        StrPrintF(args, "%d", downAt);
        number("insertion", args, FldGetInsPtPosition(f));
    }

    FrmSetFocus(form, noFocus);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
