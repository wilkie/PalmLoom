/*
 * A key over a selection too long to keep for Undo: a field with the
 * focus given text of a length, all of it selected, and FldHandleEvent of
 * a keyDownEvent, a Y and then a backspace. Where FldHandleEvent asks
 * first with an alert, the host taps Cancel, a tap a second from two
 * seconds on, each taken by the next alert there is
 * (oracle/host/record.lua): the text's length after says which it was,
 * and what FldHandleEvent answers. Then each over 100 again, the host
 * tapping OK, and FldUndo after; and each over 50, and FldUndo after.
 * The form is in keylimit.rcp.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void ask(Int16 x, Int16 y, Int32 after)
{
    Char args[40];
    Char *p;

    StrCopy(args, "tap ");
    p = probeNumber(args + 4, x);
    *p++ = ' ';
    p = probeNumber(p, y);
    StrCopy(p, " after ");
    probeNumber(p + 7, after);
    probeNumber(probeResult, 200);
    probe("pen", args, probeResult);
}

static Char text[300];

static void key(FieldType *f, const Char *name, WChar c, UInt16 length,
                Boolean undo)
{
    EventType e;
    Char args[24];
    Boolean handled;

    FldDelete(f, 0, FldGetTextLength(f));
    FldInsert(f, text, length);
    FldSetSelection(f, 0, length);
    MemSet(&e, sizeof e, 0);
    e.eType = keyDownEvent;
    e.data.keyDown.chr = c;
    handled = FldHandleEvent(f, &e);
    StrCopy(args, name);
    StrCat(args, " over ");
    probeNumber(args + StrLen(args), length);
    number("handled", args, handled);
    number("length", args, FldGetTextLength(f));
    if (undo) {
        FldUndo(f);
        number("undone", args, FldGetTextLength(f));
        number("insertion", args, FldGetInsPtPosition(f));
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const UInt16 lengths[] = {99, 100, 101, 200};
    FormType *form;
    FieldType *f;
    UInt16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    form = FrmInitForm(1700);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    FrmSetFocus(form, FrmGetObjectIndex(form, 1701));
    f = (FieldType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1701));
    for (i = 0; i < sizeof text; i++)
        text[i] = (i % 8 == 7) ? ' ' : 'a';
    for (i = 0; i < 6; i++)
        ask(66, 147, 2000 + 1000 * (Int32)i);
    ask(20, 147, 8000);
    ask(20, 147, 9000);

    probeNote("keys");
    for (i = 0; i < sizeof lengths / sizeof lengths[0]; i++)
        key(f, "Y", 'Y', lengths[i], false);
    for (i = 0; i < sizeof lengths / sizeof lengths[0]; i++)
        key(f, "backspace", chrBackspace, lengths[i], false);
    probeNote("OK");
    key(f, "Y", 'Y', 100, true);
    key(f, "backspace", chrBackspace, 100, true);
    probeNote("short");
    key(f, "Y", 'Y', 50, true);
    key(f, "backspace", chrBackspace, 50, true);

    FrmSetFocus(form, noFocus);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
