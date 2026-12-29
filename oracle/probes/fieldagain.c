/*
 * FldRecalculateField where a field is not as it was laid out, and fields
 * not justified left.
 *
 * * `scrolled`: a field of four lines of long text scrolled two lines, its
 *   insertion point in the middle: recalculated not drawing, then drawn;
 *   then scrolled again and recalculated drawing.
 * * `changed`: its text changed through its handle, shorter, then back,
 *   longer, and to nothing: each recalculated drawing.
 * * `centered` and `right`: a field of one line and one of three with that
 *   justification set: drawn, a word of it selected, inserted into, and
 *   where the insertion point is shown.
 *
 * Pictures are their hashes (picture.h), the insertion point off for them.
 */

#define ALLOW_ACCESS_TO_INTERNALS_OF_FIELDS
#include "probe.h"
#include "picture.h"

static FormType *form;

static FieldType *fieldOf(UInt16 id)
{
    return (FieldType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
}

static void drawn(const Char *name)
{
    Boolean on = InsPtEnabled();

    InsPtEnable(false);
    picture(name);
    InsPtEnable(on);
}

/* A position: one the system reads past its lines for, the insertion
 * point out of sight, as 999. */
static UInt16 place(UInt16 at)
{
    return at > 400 ? 999 : at;
}

static void state(const Char *name, FieldType *f)
{
    UInt16 scroll = 0, height = 0, visible = 0, from, to;
    Int16 x, y;
    Char *p;

    /* Of one line, the system's error. */
    if (!f->attr.singleLine)
        FldGetScrollValues(f, &scroll, &height, &visible);
    FldGetSelection(f, &from, &to);
    InsPtGetLocation(&x, &y);
    p = probeNumber(probeResult, FldGetTextLength(f));
    *p++ = ' ';
    p = probeNumber(p, FldGetScrollPosition(f));
    *p++ = ' ';
    p = probeNumber(p, place(FldGetInsPtPosition(f)));
    *p++ = ' ';
    p = probeNumber(p, scroll);
    *p++ = ' ';
    p = probeNumber(p, height);
    *p++ = ' ';
    p = probeNumber(p, visible);
    *p++ = ' ';
    p = probeNumber(p, FldGetTextHeight(f));
    *p++ = ' ';
    p = probeNumber(p, place(from));
    *p++ = ' ';
    p = probeNumber(p, place(to));
    *p++ = ' ';
    p = probeNumber(p, FldDirty(f));
    *p++ = ' ';
    p = probeNumber(p, x);
    *p++ = ' ';
    p = probeNumber(p, y);
    *p++ = ' ';
    probeNumber(p, InsPtEnabled());
    probe("state", name, probeResult);
}

static void both(const Char *name, FieldType *f)
{
    state(name, f);
    drawn(name);
}

static MemHandle text(const Char *from, UInt16 room)
{
    MemHandle h = MemHandleNew(room);

    StrCopy(MemHandleLock(h), from);
    MemHandleUnlock(h);
    return h;
}

static void change(MemHandle h, const Char *to)
{
    StrCopy(MemHandleLock(h), to);
    MemHandleUnlock(h);
}

static void again(const Char *what, FieldType *f)
{
    Char name[40];

    StrCopy(name, what);
    StrCat(name, " not drawn");
    FldRecalculateField(f, false);
    both(name, f);
    StrCopy(name, what);
    StrCat(name, " drawn after");
    FldDrawField(f);
    both(name, f);
    StrCopy(name, what);
    StrCat(name, " again");
    FldRecalculateField(f, true);
    both(name, f);
}

static void changed(const Char *what, FieldType *f, MemHandle h, const Char *to)
{
    change(h, to);
    FldRecalculateField(f, true);
    both(what, f);
}

static const Char longText[] =
    "The quick brown fox jumps over the lazy dog, and then again and "
    "again, until the dog has had enough of it.\nIt gets up.\nIt walks "
    "away, slowly, to a quieter place beneath the oak tree.\nThe end.";

static void justified(const Char *what, JustificationType how, UInt16 id, const Char *words)
{
    FieldType *f = fieldOf(id);
    Char name[40];

    FldSetTextHandle(f, text(words, 100));
    f->attr.justification = how;
    FldDrawField(f);
    StrCopy(name, what);
    StrCat(name, " given");
    both(name, f);
    FldGrabFocus(f);
    FldSetInsPtPosition(f, 2);
    StrCopy(name, what);
    StrCat(name, " focused");
    both(name, f);
    FldInsert(f, "xy", 2);
    StrCopy(name, what);
    StrCat(name, " inserted");
    both(name, f);
    FldSetSelection(f, 1, 5);
    StrCopy(name, what);
    StrCat(name, " selected");
    both(name, f);
    FldDelete(f, 1, 5);
    StrCopy(name, what);
    StrCat(name, " deleted");
    both(name, f);
    FldReleaseFocus(f);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FieldType *f;
    MemHandle h;
    Char more[300];

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(2400);
    FrmSetActiveForm(form);
    FrmDrawForm(form);

    probeNote("scrolled");
    f = fieldOf(2401);
    h = text(longText, 400);
    FldSetTextHandle(f, h);
    FldDrawField(f);
    both("given", f);
    FldSetInsPtPosition(f, 100);
    both("at 100", f);
    FldSetScrollPosition(f, 60);
    both("scrolled", f);
    again("scrolled", f);
    FldSetScrollPosition(f, 60);
    FldRecalculateField(f, true);
    both("scrolled, drawn", f);

    probeNote("changed");
    FldSetScrollPosition(f, 0);
    changed("shorter", f, h, "Short now.");
    changed("back", f, h, longText);
    StrCopy(more, longText);
    StrCat(more, " Or not quite the end, as it goes on.");
    changed("longer", f, h, more);
    changed("empty", f, h, "");

    probeNote("centered");
    justified("one centered", centerAlign, 2402, "Some words");
    justified("three centered", centerAlign, 2403, "Some words on more than a line, in all\nand one");
    probeNote("right");
    justified("one right", rightAlign, 2402, "Some words");
    justified("three right", rightAlign, 2403, "Some words on more than a line, in all\nand one");

    FrmEraseForm(form);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
