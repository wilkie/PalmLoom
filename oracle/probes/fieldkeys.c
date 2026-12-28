/*
 * What keys a field takes, given by FldHandleEvent: a numeric field, one
 * of one line, a right-aligned one of several and one of several, each
 * given the focus and typed "a1.", a linefeed, ".2", a tab, "- 3" and a
 * comma: whether each key is handled, and the text after it. Then the
 * numeric one's text selected and an "a" typed, and a "7".
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static FieldType *field(UInt16 id)
{
    FormType *form = FrmGetActiveForm();
    return FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
}

static void key(FieldType *f, const Char *name, WChar chr)
{
    EventType event;
    Char *text;
    Char args[24];

    MemSet(&event, sizeof event, 0);
    event.eType = keyDownEvent;
    event.data.keyDown.chr = chr;
    StrCopy(args, name);
    StrCat(args, " ");
    probeNumber(args + StrLen(args), chr);
    number("handled", args, FldHandleEvent(f, &event));
    text = FldGetTextPtr(f);
    probeHex(probeResult, (UInt8 *)(text ? text : ""), text ? StrLen(text) : 0);
    probe("text", args, probeResult);
}

static void typed(FormType *form, UInt16 id, const Char *name)
{
    static const Char keys[] = "a1.\n.2\t- 3,";
    FieldType *f = field(id);
    UInt16 i;

    FrmSetFocus(form, FrmGetObjectIndex(form, id));
    for (i = 0; keys[i]; i++)
        key(f, name, keys[i]);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;
    FieldType *f;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    form = FrmInitForm(2400);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    typed(form, 2402, "one line");
    typed(form, 2403, "right");
    typed(form, 2404, "several");
    typed(form, 2401, "numeric");
    f = field(2401);
    FldSetSelection(f, 0, FldGetTextLength(f));
    key(f, "selected", 'a');
    key(f, "selected", '7');
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
