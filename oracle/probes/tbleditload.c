/*
 * A table's load routine, asking of its table as it is called: whether it
 * is editing, whether its field is the one given, what is selected and the
 * field's attributes and room. Called to draw, by TblGrabFocus and by a tap,
 * the last with the most characters set to six in the routine, as JFile does,
 * and then more typed than that; and once giving an error.
 */

#include "probe.h"
#include "picture.h"

static FormType *form;
static TableType *table;
static MemHandle text;
static Boolean setMost, fails;

static void say(const Char *name, FieldType *given)
{
    Int16 row = -5, column = -5;
    FieldType *field = TblGetCurrentField(table);
    Boolean selected = TblGetSelection(table, &row, &column);
    Char *p = probeResult;

    *p++ = TblEditing(table) ? 'E' : '-';
    *p++ = !field ? '0' : given && field == given ? 'G' : 'T';
    *p++ = selected ? 'S' : '-';
    *p++ = ' ';
    p = probeNumber(p, row);
    *p++ = ' ';
    p = probeNumber(p, column);
    if (field) {
        *p++ = ' ';
        p = probeNumber(p, FldGetMaxChars(field));
        *p++ = ' ';
        p = probeNumber(p, FldGetTextLength(field));
    }
    *p = 0;
    probe("table", name, probeResult);
}

static Err load(void *of, Int16 row, Int16 column, Boolean editing,
    MemHandle *handle, Int16 *offset, Int16 *size, FieldType *field)
{
    if (row == 1)
        say(editing ? "loading to edit" : "loading to draw", field);
    if (editing && setMost && TblGetCurrentField(table))
        FldSetMaxChars(TblGetCurrentField(table), 6);
    *handle = text;
    *offset = 0;
    *size = MemHandleSize(text);
    return fails ? 5 : errNone;
}

static void turns(const Char *what)
{
    EventType event;
    UInt32 until = TimGetTicks() + 70;

    while (TimGetTicks() < until) {
        EvtGetEvent(&event, 5);
        FrmHandleEvent(form, &event);
    }
    say(what, NULL);
}

static void tap(const Char *name)
{
    probe("pen", "tap 50 45 after 200", "100");
    turns(name);
    say("typed", NULL);
    if (TblGetCurrentField(table)) {
        probeNumber(probeResult, FldInsert(TblGetCurrentField(table), "ab", 2));
        probe("FldInsert", "two", probeResult);
        say("two more", NULL);
    }
    TblReleaseFocus(table);
    FrmSetFocus(form, noFocus);
    say("let go", NULL);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    Int16 row, column;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    text = MemHandleNew(6);
    StrCopy(MemHandleLock(text), "Words");
    MemHandleUnlock(text);
    form = FrmInitForm(3810);
    table = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 3811));
    for (row = 0; row < 3; row++)
        for (column = 0; column < 4; column++)
            TblSetItemStyle(table, row, column, textTableItem);
    for (column = 0; column < 4; column++) {
        TblSetColumnUsable(table, column, true);
        if (column == 1)
            TblSetLoadDataProcedure(table, column, load);
    }
    FrmSetActiveForm(form);
    probeNote("drawn");
    FrmDrawForm(form);
    say("drawn", NULL);

    probeNote("grabbed");
    TblGrabFocus(table, 1, 1);
    say("grabbed", NULL);
    TblReleaseFocus(table);
    say("let go", NULL);

    probeNote("grabbed, an error");
    fails = true;
    TblGrabFocus(table, 1, 1);
    say("grabbed", NULL);
    TblReleaseFocus(table);
    say("let go", NULL);
    fails = false;

    probeNote("tapped");
    tap("tapped");
    probeNote("tapped, six the most");
    setMost = true;
    tap("tapped");
    picture("after");

    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
