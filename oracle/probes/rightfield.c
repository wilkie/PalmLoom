/*
 * Where the insertion point is, by InsPtGetLocation, in a field of one
 * line aligned right, empty and at the start, middle and end of "12.50";
 * the same of one aligned left; and of one as narrow as 30, at the end
 * of text that fills it and more. Each field pictured with it.
 */

#include "probe.h"
#include "picture.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void at(FieldType *field, UInt16 offset, const Char *what)
{
    Int16 x = -1, y = -1;
    FldSetInsertionPoint(field, offset);
    FldReleaseFocus(field);
    FldGrabFocus(field);
    InsPtGetLocation(&x, &y);
    number("x", what, x);
    number("y", what, y);
    picture(what);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;
    FieldType *right, *narrow, *left;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(2500);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    right = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 2501));
    narrow = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 2502));
    left = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 2503));
    at(right, 0, "right, empty");
    FldInsert(right, "12.50", 5);
    at(right, 0, "right, start");
    at(right, 2, "right, middle");
    at(right, 5, "right, end");
    FldReleaseFocus(right);
    at(left, 0, "left, empty");
    FldInsert(left, "12.50", 5);
    at(left, 0, "left, start");
    at(left, 2, "left, middle");
    at(left, 5, "left, end");
    FldReleaseFocus(left);
    FldInsert(narrow, "WWWWWWWW", 8);
    number("length", "narrow", FldGetTextLength(narrow));
    at(narrow, FldGetTextLength(narrow), "narrow, end");
    FldReleaseFocus(narrow);
    FrmEraseForm(form);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
