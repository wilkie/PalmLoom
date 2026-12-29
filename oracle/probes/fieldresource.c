/*
 * A field given a string resource of the program's own as its text, as
 * Demona gives one: its text, length and handle after, drawn, scrolled,
 * and taken from it again; the chunk's size before and after, and the
 * string after. Twice, the second in place of the first.
 */

#include "probe.h"
#include "picture.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormPtr form;
    FieldPtr field;
    MemHandle one, two;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1000);
    field = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1001));
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    one = DmGetResource('tSTR', 1000);
    two = DmGetResource('tSTR', 1001);
    number("size", "one", MemHandleSize(one));
    number("size", "two", MemHandleSize(two));
    FldSetTextHandle(field, one);
    number("handle is it", "one", FldGetTextHandle(field) == one);
    number("length", "one", FldGetTextLength(field));
    probe("text", "one", FldGetTextPtr(field));
    number("lines", "one", FldCalcFieldHeight(FldGetTextPtr(field), 140));
    number("dirty", "one", FldDirty(field));
    FldDrawField(field);
    picture("one");
    number("scrollable", "one", FldScrollable(field, winDown));
    FldScrollField(field, 1, winDown);
    picture("one scrolled");
    FldSetTextHandle(field, two);
    number("length", "two", FldGetTextLength(field));
    FldDrawField(field);
    picture("two");
    number("size", "one after", MemHandleSize(one));
    FldSetTextHandle(field, 0);
    number("size", "two after", MemHandleSize(two));
    number("length", "none", FldGetTextLength(field));
    FldDrawField(field);
    picture("none");
    DmReleaseResource(one);
    DmReleaseResource(two);
    FrmEraseForm(form);
    FrmDeleteForm(form);
    probe("string", "one after", MemHandleLock(DmGetResource('tSTR', 1000)));
    probeEnd();
    return 0;
}
