/*
 * FldScrollField down near the end of the text: a field of four lines,
 * holding first ten lines of linefeeds, "1" to "10", then a text that
 * wraps to six lines (the fields probe's), each scrolled to its top and
 * then down three lines at a time until it is no longer scrollable, then
 * by three more, and from the top by nine. Then the wrapping text, each
 * time inserted into the field emptied: as the insertion leaves it, down
 * a line twice, to its top and down three; set to offset 40 and down a
 * line; from the top down two and then one; up a line and down three;
 * down two as left; down a line five times. The field's lines after each:
 * its visible and blank lines, scroll position, whether scrollable up and
 * down, and FldGetScrollValues'. Then, with the focus, the attributes
 * as the insertion point is scrolled out of sight and keys are typed
 * (focused, far), and as text is given by FldSetText (given); then
 * fields of forms made anew, given text before they are drawn, as the
 * To Do List gives a note, from a handle, a record, with autoShift, after
 * FldSetFont (undrawn, stored, fonted).
 */

#include "probe.h"

static FormType *form;

static void number_(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static Char *field(Char *p, Int32 value)
{
    *p++ = ' ';
    return probeNumber(p, value);
}

static void lines(const Char *text, const Char *step, FieldType *f)
{
    UInt16 scroll, height, shown;
    Char name[40];
    Char *p;

    StrCopy(name, text);
    StrCat(name, " ");
    StrCat(name, step);
    FldGetScrollValues(f, &scroll, &height, &shown);
    p = probeNumber(probeResult, FldGetVisibleLines(f));
    p = field(p, FldGetNumberOfBlankLines(f));
    p = field(p, FldGetScrollPosition(f));
    p = field(p, FldScrollable(f, winUp));
    p = field(p, FldScrollable(f, winDown));
    p = field(p, scroll);
    p = field(p, height);
    field(p, shown);
    probe("visible blank position up down values", name, probeResult);
}

static void inserted(const Char *text, FieldType *f)
{
    FldDelete(f, 0, FldGetTextLength(f));
    FldInsert(f, text, StrLen(text));
}

static void scrolled(const Char *text, FieldType *f)
{
    UInt16 i;

    FldDelete(f, 0, FldGetTextLength(f));
    FldInsert(f, text, StrLen(text));
    FldSetScrollPosition(f, 0);
    lines(text[0] == '1' ? "linefeeds" : "wrapped", "top", f);
    for (i = 0; i < 6 && FldScrollable(f, winDown); i++) {
        FldScrollField(f, 3, winDown);
        lines(text[0] == '1' ? "linefeeds" : "wrapped", "down 3", f);
    }
    FldScrollField(f, 3, winDown);
    lines(text[0] == '1' ? "linefeeds" : "wrapped", "down 3 more", f);
    FldSetScrollPosition(f, 0);
    FldScrollField(f, 9, winDown);
    lines(text[0] == '1' ? "linefeeds" : "wrapped", "down 9 from the top", f);
}

/* The field's attributes, as a number. */
static void attributes(const Char *step, FieldType *f)
{
    FieldAttrType attr;
    UInt16 bits;

    FldGetAttributes(f, &attr);
    MemMove(&bits, &attr, sizeof bits);
    number_("attributes", step, bits);
}

/* A key typed into the field, as the system gives one to it. */
static void typed(FieldType *f, WChar c)
{
    EventType e;

    MemSet(&e, sizeof e, 0);
    e.eType = keyDownEvent;
    e.data.keyDown.chr = c;
    FldHandleEvent(f, &e);
}

/* The wrapping text with the focus: inserted, the insertion point at its
 * end and shown; scrolled to the top by FldSetScrollPosition, a key
 * typed; again, scrolled to the top by FldScrollField up, a key typed;
 * again, FldSetScrollPosition to the top and FldScrollField down a line,
 * a key typed. The attributes and lines after each; whether events
 * wait. Then the field given a scroll bar: inserted, up two, a key typed;
 * its attributes and lines after, and whether events wait. */
static void focused(const Char *text, FieldType *f)
{
    FrmSetFocus(form, FrmGetObjectIndex(form, 1302));
    inserted(text, f);
    attributes("inserted", f);
    FldSetScrollPosition(f, 0);
    attributes("position 0", f);
    typed(f, 'X');
    attributes("position 0 typed", f);
    lines("focus", "position 0 typed", f);
    inserted(text, f);
    FldScrollField(f, 2, winUp);
    attributes("scrolled up", f);
    lines("focus", "scrolled up", f);
    typed(f, 'X');
    attributes("scrolled up typed", f);
    lines("focus", "scrolled up typed", f);
    inserted(text, f);
    FldSetScrollPosition(f, 0);
    FldScrollField(f, 1, winDown);
    attributes("position 0 down 1", f);
    typed(f, 'X');
    attributes("position 0 down 1 typed", f);
    lines("focus", "position 0 down 1 typed", f);
    number_("waiting", "focus", EvtEventAvail());
    {
        FieldAttrType attr;

        FldGetAttributes(f, &attr);
        attr.hasScrollBar = true;
        FldSetAttributes(f, &attr);
    }
    inserted(text, f);
    FldScrollField(f, 2, winUp);
    attributes("scroll bar scrolled up", f);
    typed(f, 'X');
    attributes("scroll bar scrolled up typed", f);
    lines("scroll bar", "scrolled up typed", f);
    number_("waiting", "scroll bar", EvtEventAvail());
    FrmSetFocus(form, noFocus);
}

/* Ten lines of linefeeds with the focus: inserted, the insertion point
 * at the end; to the top by FldSetScrollPosition, the insertion point
 * six lines below those shown, a key typed; to the top by FldScrollField
 * up, likewise; again, waiting a second in EvtGetEvent before the key,
 * the insertion point blinking; the lines after each. */
static void far(const Char *text, FieldType *f)
{
    FrmSetFocus(form, FrmGetObjectIndex(form, 1302));
    inserted(text, f);
    FldSetScrollPosition(f, 0);
    typed(f, 'X');
    lines("far", "position 0 typed", f);
    inserted(text, f);
    FldScrollField(f, 6, winUp);
    lines("far", "scrolled up", f);
    typed(f, 'X');
    lines("far", "scrolled up typed", f);
    inserted(text, f);
    FldScrollField(f, 6, winUp);
    {
        EventType e;
        UInt16 i;

        for (i = 0; i < 5; i++)
            EvtGetEvent(&e, 20);
    }
    attributes("far waited", f);
    typed(f, 'X');
    attributes("far waited typed", f);
    lines("far", "waited typed", f);
    FrmSetFocus(form, noFocus);
}

/* Ten lines given by FldSetText, in a handle of their own, as the To Do
 * List gives a note, from its start or 8 bytes in; drawn, given the focus; a key typed, or first paged
 * down to the end and up again by FldScrollField of three lines. The
 * attributes before the key, the lines after. */
static void given(const Char *text, FieldType *f, Boolean paged, UInt16 offset)
{
    MemHandle h = MemHandleNew(offset + StrLen(text) + 1);
    const Char *step = offset ? "given at 8" : paged ? "given paged" : "given";
    Char *p;

    FrmSetFocus(form, noFocus);
    attributes(paged ? "given paged before" : offset ? "given at 8 before" : "given before", f);
    FldSetTextHandle(f, 0);
    attributes(paged ? "given paged handle none" : offset ? "given at 8 handle none" : "given handle none", f);
    p = (Char *)MemHandleLock(h);
    MemSet(p, offset, 'a');
    StrCopy(p + offset, text);
    MemHandleUnlock(h);
    FldSetText(f, h, offset, StrLen(text) + 1);
    FldDrawField(f);
    FrmSetFocus(form, FrmGetObjectIndex(form, 1302));
    lines(step, "focused", f);
    if (paged) {
        FldScrollField(f, 3, winDown);
        FldScrollField(f, 3, winDown);
        FldScrollField(f, 3, winUp);
        FldScrollField(f, 3, winUp);
        lines(step, "paged", f);
    }
    attributes(step, f);
    typed(f, 'X');
    lines(step, "typed", f);
    number_("insertion", step, FldGetInsPtPosition(f));
    FrmSetFocus(form, noFocus);
    FldSetTextHandle(f, 0);
    MemHandleFree(h);
}

/* Ten lines given by FldSetText to the field of a form made anew and not
 * yet drawn, as the To Do List gives a note; the form drawn, the field
 * given the focus; the attributes and lines; a key typed; the lines and
 * the insertion point after. */
static void undrawn(const Char *text)
{
    MemHandle h = MemHandleNew(StrLen(text) + 1);
    FieldType *f;

    form = FrmInitForm(1300);
    FrmSetActiveForm(form);
    f = (FieldType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1302));
    StrCopy((Char *)MemHandleLock(h), text);
    MemHandleUnlock(h);
    FldSetText(f, h, 0, StrLen(text) + 1);
    attributes("undrawn given", f);
    FrmDrawForm(form);
    attributes("undrawn drawn", f);
    FrmSetFocus(form, FrmGetObjectIndex(form, 1302));
    attributes("undrawn focused", f);
    lines("undrawn", "focused", f);
    typed(f, 'X');
    lines("undrawn", "typed", f);
    number_("insertion", "undrawn", FldGetInsPtPosition(f));
    FrmSetFocus(form, noFocus);
    FldSetTextHandle(f, 0);
    MemHandleFree(h);
    FrmDeleteForm(form);
}

/* Ten lines in a record of a database the probe makes, given by
 * FldSetText to the field of a form made anew, as the To Do List gives a
 * note; drawn, focused, a key typed; the lines and insertion point after.
 * The database deleted after. */
static void stored(const Char *text, Boolean shift)
{
    const Char *step = shift ? "stored shifting" : "stored";
    DmOpenRef db;
    LocalID id;
    UInt16 at = 0, size = StrLen(text) + 1;
    MemHandle h;
    FieldType *f;

    DmCreateDatabase(0, "PalmLoom Scroll", 'plsc', 'DATA', false);
    id = DmFindDatabase(0, "PalmLoom Scroll");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    h = DmNewRecord(db, &at, size);
    DmWrite(MemHandleLock(h), 0, text, size);
    MemHandleUnlock(h);
    DmReleaseRecord(db, at, true);
    h = DmGetRecord(db, 0);
    form = FrmInitForm(1300);
    FrmSetActiveForm(form);
    f = (FieldType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1302));
    if (shift) {
        FieldAttrType attr;

        FldGetAttributes(f, &attr);
        attr.autoShift = true;
        FldSetAttributes(f, &attr);
    }
    FldSetText(f, h, 0, size);
    FrmDrawForm(form);
    FrmSetFocus(form, FrmGetObjectIndex(form, 1302));
    attributes(shift ? "stored shifting focused" : "stored focused", f);
    lines(step, "focused", f);
    typed(f, 'X');
    lines(step, "typed", f);
    number_("insertion", step, FldGetInsPtPosition(f));
    FrmSetFocus(form, noFocus);
    FldSetTextHandle(f, 0);
    DmReleaseRecord(db, 0, true);
    FrmDeleteForm(form);
    DmCloseDatabase(db);
    DmDeleteDatabase(0, id);
}

/* As the To Do List shows a note: a form made anew, the field's font set
 * by FldSetFont, ten lines given by FldSetText, drawn, focused, a key
 * typed. The attributes after each, the lines and insertion point after. */
static void fonted(const Char *text)
{
    MemHandle h = MemHandleNew(StrLen(text) + 1);
    FieldType *f;

    form = FrmInitForm(1300);
    FrmSetActiveForm(form);
    f = (FieldType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1302));
    FldSetFont(f, stdFont);
    attributes("fonted font", f);
    StrCopy((Char *)MemHandleLock(h), text);
    MemHandleUnlock(h);
    FldSetText(f, h, 0, StrLen(text) + 1);
    attributes("fonted given", f);
    FrmDrawForm(form);
    attributes("fonted drawn", f);
    FrmSetFocus(form, FrmGetObjectIndex(form, 1302));
    attributes("fonted focused", f);
    typed(f, 'X');
    lines("fonted", "typed", f);
    number_("insertion", "fonted", FldGetInsPtPosition(f));
    FrmSetFocus(form, noFocus);
    FldSetTextHandle(f, 0);
    MemHandleFree(h);
    FrmDeleteForm(form);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FieldType *f;
    static const Char tenLines[] = "1\n2\n3\n4\n5\n6\n7\n8\n9\n10";
    static const Char longText[] =
        "The quick brown fox jumps over the lazy dog. Pack my box with five dozen liquor jugs, and then some more words.";

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    form = FrmInitForm(1300);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    f = (FieldType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1302));
    scrolled(tenLines, f);
    scrolled(longText, f);
    FldDelete(f, 0, FldGetTextLength(f));
    FldInsert(f, longText, StrLen(longText));
    lines("inserted", "as left", f);
    FldScrollField(f, 1, winDown);
    lines("inserted", "down 1", f);
    FldScrollField(f, 1, winDown);
    lines("inserted", "down 1 more", f);
    FldSetScrollPosition(f, 0);
    lines("inserted", "top", f);
    FldScrollField(f, 3, winDown);
    lines("inserted", "down 3", f);
    inserted(longText, f);
    FldSetScrollPosition(f, 40);
    lines("position 40", "set", f);
    FldScrollField(f, 1, winDown);
    lines("position 40", "down 1", f);
    inserted(longText, f);
    FldSetScrollPosition(f, 0);
    FldScrollField(f, 2, winDown);
    lines("down 2", "from the top", f);
    FldScrollField(f, 1, winDown);
    lines("down 2", "down 1", f);
    inserted(longText, f);
    FldScrollField(f, 1, winUp);
    lines("up 1", "as left", f);
    FldScrollField(f, 3, winDown);
    lines("up 1", "down 3", f);
    inserted(longText, f);
    FldScrollField(f, 2, winDown);
    lines("down 2", "as left", f);
    inserted(longText, f);
    {
        UInt16 i;

        for (i = 0; i < 5; i++) {
            FldScrollField(f, 1, winDown);
            lines("down 1", "again", f);
        }
    }
    focused(longText, f);
    far(tenLines, f);
    given(tenLines, f, false, 0);
    given(tenLines, f, true, 0);
    given(tenLines, f, false, 8);
    FrmDeleteForm(form);
    undrawn(tenLines);
    stored(tenLines, false);
    stored(tenLines, true);
    fonted(tenLines);
    probeEnd();
    return 0;
}
