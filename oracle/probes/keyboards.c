/*
 * Which keyboard SysKeyboardDialog opens: the international's, asked for;
 * and by default, for a numeric field, under num lock, under caps lock
 * and with the upper shift set. Each pictured, and pictured after a key
 * and Done, with the field's text. Then a dialog with no handler, its
 * selector trigger, its repeating button, its list and its gadget tapped,
 * each pictured, and OK. The forms are in keyboards.rcp.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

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

static void later(const Char *name, const Char *what, UInt32 after)
{
    Char label[40];

    StrCopy(label, name);
    StrCat(label, " ");
    StrCat(label, what);
    pictureLater(label, after);
}

static FormType *form;

static void drain(void)
{
    EventType e;
    UInt16 i;

    for (i = 0; i < 6; i++) {
        EvtGetEvent(&e, 5);
        SysHandleEvent(&e);
    }
}

static void open(const Char *name, KeyboardType kind, UInt16 id, UInt16 which)
{
    FieldType *f = FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
    Char *text;
    UInt8 kept[128];
    UInt16 i, n;

    FldDelete(f, 0, FldGetTextLength(f));
    FrmSetFocus(form, FrmGetObjectIndex(form, id));
    drain();
    if (which)
        GrfSetState(which == 1, which == 2, which == 3);
    later(name, "opened", 1200);
    ask(60, 88, 1500);
    later(name, "typed", 2700);
    ask(22, 150, 3000);
    SysKeyboardDialog(kind);
    InsPtEnable(false);
    picture(name);
    text = FldGetTextPtr(f);
    n = FldGetTextLength(f);
    number("length", name, n);
    for (i = 0; i < n; i++)
        kept[i] = text[i];
    number("hash", name, crc32(kept, n));
    (void)kept;
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *dialog;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1600);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    open("international", 2, 1601, 0);
    open("numeric", kbdDefault, 1602, 0);
    open("num lock", kbdDefault, 1601, 2);
    open("caps lock", kbdDefault, 1601, 1);
    open("shift", kbdDefault, 1601, 3);
    GrfSetState(false, false, false);
    drain();

    dialog = FrmInitForm(2500);
    ask(80, 66, 1000);
    pictureLater("selector", 1900);
    ask(80, 86, 2200);
    pictureLater("repeating", 3100);
    ask(110, 78, 3400);
    pictureLater("list", 4300);
    ask(20, 115, 4600);
    pictureLater("gadget", 5500);
    ask(20, 146, 5800);
    number("FrmDoDialog", "", FrmDoDialog(dialog));
    number("the list", "", LstGetSelection((ListType *)FrmGetObjectPtr(dialog, FrmGetObjectIndex(dialog, 2508))));
    FrmDeleteForm(dialog);
    picture("after");
    probeEnd();
    return 0;
}
