/*
 * What ends a Graffiti shortcut before its name is written: in a form of
 * two fields, the first with the focus, the shortcut stroke then an i, a
 * letter no shortcut's name begins with; the stroke, a tap in the same
 * field, then an i; the stroke, a tap in the other field, then an i; and
 * the punctuation shift, a tap in the first field, and an i. The form's
 * own handling throughout; each field's text, in hexadecimal, after each.
 */

#include "probe.h"

static FormPtr form;

static void text(const Char *when)
{
    static const UInt16 ids[] = {1701, 1702};
    UInt16 i;

    for (i = 0; i < 2; i++) {
        FieldPtr field = (FieldPtr)FrmGetObjectPtr(form, FrmGetObjectIndex(form, ids[i]));
        Char *p = FldGetTextPtr(field);

        probeResult[0] = 0;
        if (p)
            probeHex(probeResult, (UInt8 *)p, FldGetTextLength(field));
        probe(i ? "second" : "first", when, probeResult);
    }
}

static void wait(UInt32 ticks)
{
    UInt32 end = TimGetTicks() + ticks;
    EventType event;
    UInt16 error;

    while (TimGetTicks() < end) {
        EvtGetEvent(&event, 10);
        if (!SysHandleEvent(&event) && !MenuHandleEvent(0, &event, &error))
            FrmHandleEvent(form, &event);
    }
}

#define SHORTCUT "stroke 35,190 65,190 50,172 50,208 after 100"
#define LETTER_I "stroke 50,172 50,208 after 100"

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    form = FrmInitForm(1700);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    FrmSetFocus(form, FrmGetObjectIndex(form, 1701));

    probe("pen", SHORTCUT, "1000");
    wait(200);
    probe("pen", LETTER_I, "1000");
    wait(200);
    text("no tap");

    probe("pen", SHORTCUT, "1000");
    wait(200);
    text("begun");
    probe("pen", "tap 100 36 after 100", "200");
    wait(100);
    text("tapped");
    probe("pen", LETTER_I, "1000");
    wait(200);
    text("tapped, an i");

    probe("pen", SHORTCUT, "1000");
    wait(200);
    probe("pen", "tap 100 66 after 100", "200");
    wait(100);
    text("the other tapped");
    probe("pen", LETTER_I, "1000");
    wait(200);
    text("the other tapped, an i");

    probe("pen", "tap 60 190 after 100", "200");
    wait(100);
    probe("pen", "tap 100 36 after 100", "200");
    wait(100);
    probe("pen", LETTER_I, "1000");
    wait(200);
    text("the punctuation shift, the first tapped, an i");

    probe("pen", "tap 60 190 after 100", "200");
    wait(100);
    probe("pen", "tap 100 36 after 100", "200");
    wait(100);
    probe("pen", LETTER_I, "1000");
    wait(200);
    text("the punctuation shift, the same tapped, an i");

    FrmEraseForm(form);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
