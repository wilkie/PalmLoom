/*
 * How long a selection FldPaste keeps for Undo: a field given text of a
 * length, all of it selected, and a one-character clipboard pasted over
 * it. Where the selection is too long to keep, FldPaste asks first with
 * an alert, and the host taps Cancel, a tap a second from two seconds on,
 * each taken by the next alert there is (oracle/host/record.lua): the
 * text's length after says which it was, the length it had where the
 * paste was cancelled, one where there was no alert. The form is in
 * pastelimit.rcp.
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

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const UInt16 lengths[] = {32, 64, 80, 99, 100, 101, 102, 128, 200};
    FormType *form;
    FieldType *f;
    UInt16 i, length;
    Char args[16];

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    form = FrmInitForm(1600);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    f = (FieldType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1601));
    for (i = 0; i < sizeof text; i++)
        text[i] = (i % 8 == 7) ? ' ' : 'a';
    ClipboardAddItem(clipboardText, "Z", 1);
    for (i = 0; i < 9; i++)
        ask(66, 147, 2000 + 1000 * (Int32)i);

    probeNote("pasted");
    for (i = 0; i < sizeof lengths / sizeof lengths[0]; i++) {
        length = lengths[i];
        FldDelete(f, 0, FldGetTextLength(f));
        FldInsert(f, text, length);
        FldSetSelection(f, 0, length);
        FldPaste(f);
        StrCopy(args, "over ");
        probeNumber(args + 5, length);
        number("length", args, FldGetTextLength(f));
    }

    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
