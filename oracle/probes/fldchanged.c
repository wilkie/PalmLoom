/*
 * FldHandleEvent of a fldChangedEvent: a single-line field forty pixels
 * wide given the alphabet, its insertion point at the end and its scroll
 * position at the start, with the focus and without; and a wide field with
 * the focus. Each: what FldHandleEvent answers, the scroll position and
 * insertion point after, and whether an event is queued after. The form
 * is in fldchanged.rcp.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void changed(FormType *form, UInt16 id, Boolean focus, const Char *name)
{
    FieldType *f = (FieldType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
    EventType e;

    FrmSetFocus(form, noFocus);
    FldDelete(f, 0, FldGetTextLength(f));
    FldInsert(f, "abcdefghijklmnopqrstuvwxyz", 26);
    if (focus)
        FrmSetFocus(form, FrmGetObjectIndex(form, id));
    FldSetInsPtPosition(f, 26);
    FldSetScrollPosition(f, 0);
    number("scroll before", name, FldGetScrollPosition(f));
    MemSet(&e, sizeof e, 0);
    e.eType = fldChangedEvent;
    e.data.fldChanged.fieldID = id;
    e.data.fldChanged.pField = f;
    number("handled", name, FldHandleEvent(f, &e));
    number("scroll", name, FldGetScrollPosition(f));
    number("insertion", name, FldGetInsPtPosition(f));
    number("queued", name, EvtEventAvail());
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    form = FrmInitForm(1750);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    changed(form, 1751, true, "narrow focused");
    changed(form, 1751, false, "narrow");
    changed(form, 1752, true, "wide focused");
    FrmSetFocus(form, noFocus);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
