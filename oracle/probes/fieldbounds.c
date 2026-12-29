/*
 * A field's bounds set while it shows: FldSetBounds, and
 * FrmSetObjectBounds, which sets a field's the same way. A field of three
 * lines of long text made five lines high, two, as many but wider, moved,
 * and drawn again after; the same scrolled two lines, with the insertion
 * point in it, with no text, erased, and with room past its text's end;
 * and a field of one line. Its lines, what it scrolls by, where the
 * insertion point is, and pictures (picture.h), the insertion point off.
 */

#define ALLOW_ACCESS_TO_INTERNALS_OF_FIELDS
#include "probe.h"
#include "picture.h"

static FormType *form;

static FieldType *fieldOf(UInt16 id)
{
    return (FieldType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
}

static void state(const Char *name, FieldType *f)
{
    UInt16 scroll = 0, height = 0, visible = 0, i, count;
    Int16 x, y;
    Boolean on;
    Char *p;

    if (!f->attr.singleLine)
        FldGetScrollValues(f, &scroll, &height, &visible);
    InsPtGetLocation(&x, &y);
    p = probeNumber(probeResult, FldGetVisibleLines(f));
    *p++ = ' ';
    p = probeNumber(p, scroll);
    *p++ = ' ';
    p = probeNumber(p, height);
    *p++ = ' ';
    p = probeNumber(p, visible);
    *p++ = ' ';
    p = probeNumber(p, x);
    *p++ = ' ';
    p = probeNumber(p, y);
    *p++ = ' ';
    probeNumber(p, InsPtEnabled());
    probe("state", name, probeResult);

    /* Its lines as it keeps them, each where it starts and how long. */
    if (f->lines) {
        count = (UInt16)(MemPtrSize(f->lines) / sizeof(LineInfoType));
        p = probeResult;
        *p = 0;
        for (i = 0; i < count && i < 8; i++) {
            p = probeNumber(p, f->lines[i].start);
            *p++ = '+';
            p = probeNumber(p, f->lines[i].length);
            *p++ = ' ';
            *p = 0;
        }
        probe("lines", name, probeResult);
    }
    on = InsPtEnabled();
    InsPtEnable(false);
    picture(name);
    InsPtEnable(on);
}

static void bounds(const Char *name, FieldType *f, Int16 x, Int16 y, Int16 w, Int16 h)
{
    RectangleType r;

    RctSetRectangle(&r, x, y, w, h);
    FldSetBounds(f, &r);
    state(name, f);
}

static void fresh(FieldType *f, const Char *text)
{
    RectangleType r;
    MemHandle h = FldGetTextHandle(f), made = 0;

    FldEraseField(f);
    FldSetTextHandle(f, 0);
    if (h)
        MemHandleFree(h);
    RctSetRectangle(&r, 4, 20, 70, 33);
    FldSetBounds(f, &r);
    if (text) {
        made = MemHandleNew(StrLen(text) + 1);
        StrCopy(MemHandleLock(made), text);
        MemHandleUnlock(made);
    }
    FldSetTextHandle(f, made);
    FrmDrawForm(form);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const Char text[] =
        "One two three four five six seven eight nine ten eleven twelve "
        "thirteen fourteen fifteen sixteen seventeen eighteen";
    FieldType *f, *one;
    RectangleType r;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(2900);
    FrmSetActiveForm(form);
    f = fieldOf(2901);
    one = fieldOf(2902);

    probeNote("shown");
    fresh(f, text);
    state("three", f);
    bounds("five", f, 4, 20, 70, 55);
    bounds("two", f, 4, 20, 70, 22);
    FldDrawField(f);
    state("two drawn", f);

    probeNote("wider");
    fresh(f, text);
    bounds("wider", f, 4, 20, 110, 33);
    FldDrawField(f);
    state("wider drawn", f);
    fresh(f, text);
    bounds("wider and taller", f, 4, 20, 110, 55);
    FldRecalculateField(f, true);
    state("wider recalculated", f);

    probeNote("moved");
    fresh(f, text);
    bounds("moved", f, 40, 40, 70, 33);
    fresh(f, text);
    bounds("moved and taller", f, 40, 40, 70, 44);
    fresh(f, text);
    bounds("part of a line more", f, 4, 20, 70, 40);

    probeNote("scrolled");
    fresh(f, text);
    FldScrollField(f, 2, winDown);
    state("scrolled", f);
    bounds("scrolled, taller", f, 4, 20, 70, 55);
    fresh(f, text);
    FldScrollField(f, 9, winDown);
    state("at its end", f);
    bounds("at its end, taller", f, 4, 20, 70, 55);

    fresh(f, text);
    FldScrollField(f, 2, winDown);
    bounds("scrolled, wider", f, 4, 20, 110, 33);
    FldRecalculateField(f, true);
    state("scrolled, recalculated", f);

    probeNote("text");
    fresh(f, 0);
    bounds("none, taller", f, 4, 20, 70, 55);
    fresh(f, "Short");
    bounds("short, taller", f, 4, 20, 70, 55);
    fresh(f, text);
    FldEraseField(f);
    bounds("erased, taller", f, 4, 20, 70, 55);

    probeNote("focus");
    fresh(f, text);
    FrmSetFocus(form, FrmGetObjectIndex(form, 2901));
    FldSetInsPtPosition(f, 16);
    state("focus", f);
    bounds("focus, taller", f, 4, 20, 70, 55);
    bounds("focus, moved", f, 30, 30, 70, 55);
    FrmSetFocus(form, noFocus);

    probeNote("form");
    fresh(f, text);
    RctSetRectangle(&r, 4, 20, 70, 55);
    FrmSetObjectBounds(form, FrmGetObjectIndex(form, 2901), &r);
    state("by the form", f);

    probeNote("one line");
    fresh(f, "Above");
    FldInsert(one, "One line", 8);
    state("one", one);
    bounds("one, taller", one, 4, 110, 70, 24);
    bounds("one, wider", one, 4, 110, 100, 24);

    FldSetTextHandle(f, 0);
    FrmEraseForm(form);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
