/*
 * FldSetInsertionPoint beside FldSetInsPtPosition: a field of two lines,
 * sixty wide, given text of eight lines, scrolled to its top, something
 * selected; the insertion point set at 0, on the sixth line, and past the
 * end, with the focus and without. Each: the insertion point, the scroll
 * position, the selection and whether the field has the focus after. The
 * form is in fldinsertion.rcp.
 */

#include "probe.h"

static const Char text[] = "one two three four five six seven eight nine ten eleven twelve "
                           "thirteen fourteen fifteen sixteen";

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void set(FormType *form, FieldType *f, Boolean focus, Boolean other, UInt16 at,
                const Char *name)
{
    UInt16 start, end;

    FrmSetFocus(form, focus ? FrmGetObjectIndex(form, 1761) : noFocus);
    FldSetInsPtPosition(f, 0);
    FldSetScrollPosition(f, 0);
    FldSetSelection(f, 1, 3);
    if (other)
        FldSetInsPtPosition(f, at);
    else
        FldSetInsertionPoint(f, at);
    number("insertion", name, FldGetInsPtPosition(f));
    number("scroll", name, FldGetScrollPosition(f));
    FldGetSelection(f, &start, &end);
    number("selection start", name, start);
    number("selection end", name, end);
    number("focus", name, FrmGetFocus(form) != noFocus);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;
    FieldType *f;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    form = FrmInitForm(1760);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    f = (FieldType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1761));
    FldInsert(f, text, StrLen(text));
    number("length", "", FldGetTextLength(f));

    set(form, f, true, false, 0, "start focused");
    set(form, f, true, false, 70, "sixth line focused");
    set(form, f, true, false, 150, "past focused");
    set(form, f, false, false, 70, "sixth line");
    set(form, f, true, true, 70, "InsPt sixth line focused");
    set(form, f, false, true, 70, "InsPt sixth line");

    FrmSetFocus(form, noFocus);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
