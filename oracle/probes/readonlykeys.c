/*
 * Keys given by FldHandleEvent to a field that cannot be edited, of text
 * set, the insertion point at its end: characters, a space, a linefeed, a
 * backspace and the arrows, and to one that can, the same: whether each is
 * handled, and the text and the insertion point after it; and to that one
 * with the command key, a letter.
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

static void key(FieldType *f, const Char *name, WChar chr, UInt16 modifiers)
{
    EventType event;
    Char *text;
    Char args[24];

    MemSet(&event, sizeof event, 0);
    event.eType = keyDownEvent;
    event.data.keyDown.chr = chr;
    event.data.keyDown.modifiers = modifiers;
    StrCopy(args, name);
    StrCat(args, " ");
    probeNumber(args + StrLen(args), chr);
    number("handled", args, FldHandleEvent(f, &event));
    text = FldGetTextPtr(f);
    probeHex(probeResult, (UInt8 *)(text ? text : ""), text ? StrLen(text) : 0);
    probe("text", args, probeResult);
    number("insertion", args, FldGetInsPtPosition(f));
}

static void typed(FormType *form, UInt16 id, const Char *name)
{
    static const Char keys[] = "a \n\b\034\035\036\037b";
    FieldType *f = field(id);
    UInt16 i;
    MemHandle h = MemHandleNew(20);
    Char *text = MemHandleLock(h);

    StrCopy(text, "text");
    MemHandleUnlock(h);
    FldSetTextHandle(f, h);
    FldDrawField(f);
    FldSetInsPtPosition(f, 4);
    FrmSetFocus(form, FrmGetObjectIndex(form, id));
    for (i = 0; keys[i]; i++)
        key(f, name, keys[i], 0);
    key(f, "command", 'x', commandKeyMask);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    form = FrmInitForm(2500);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    typed(form, 2501, "read only");
    typed(form, 2502, "editable");
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
