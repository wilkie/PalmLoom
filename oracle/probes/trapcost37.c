/*
 * As trapcost, of calls charged by a few programs' traces alone:
 * FrmCopyLabel by the label's place, its text's length, its font and its
 * lines, its form hidden and shown; FldScrollField by lines and up and
 * down; FldGrabFocus of a field and of the one that has it, with
 * FldReleaseFocus; TblRedrawTable with rows invalid, one or all, and none.
 */

#include "probe.h"

static UInt32 before;
static FormPtr form;

static void start(void)
{
    before = TimGetTicks();
    while (TimGetTicks() == before)
        ;
    before = TimGetTicks();
}

static void report(const Char *name)
{
    probeNumber(probeResult, (Int32)(TimGetTicks() - before));
    probe("ticks", name, probeResult);
}

static void label(const Char *name, UInt16 id, const Char *text, UInt16 times)
{
    UInt16 i;

    start();
    for (i = 0; i < times; i++)
        FrmCopyLabel(form, id, text);
    report(name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FieldPtr field, other;
    TablePtr table;
    MemHandle h;
    Char *p;
    UInt16 i, row;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    form = FrmInitForm(2000);
    FrmSetActiveForm(form);
    field = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 2007));
    other = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 2008));
    table = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 2009));

    label("FrmCopyLabel hidden, first, none, 2000", 2001, "", 2000);
    label("FrmCopyLabel hidden, first, 10, 2000", 2001, "0123456789", 2000);
    label("FrmCopyLabel hidden, first, 40, 2000", 2001, "0123456789012345678901234567890123456789", 2000);
    label("FrmCopyLabel hidden, sixth, 10, 2000", 2006, "0123456789", 2000);

    h = MemHandleNew(260);
    p = MemHandleLock(h);
    for (i = 0; i < 20; i++)
        StrCopy(p + i * 7, "line a\n");
    MemHandleUnlock(h);
    FldSetTextHandle(field, h);
    for (row = 0; row < 4; row++) {
        TblSetItemStyle(table, row, 0, labelTableItem);
        TblSetItemPtr(table, row, 0, "label");
        TblSetItemStyle(table, row, 1, numericTableItem);
        TblSetItemInt(table, row, 1, 100 + row);
    }
    TblSetColumnUsable(table, 0, true);
    TblSetColumnUsable(table, 1, true);
    FrmDrawForm(form);

    label("FrmCopyLabel shown, first, none, 600", 2001, "", 600);
    label("FrmCopyLabel shown, first, 1, 400", 2001, "0", 400);
    label("FrmCopyLabel shown, first, 10, 200", 2001, "0123456789", 200);
    label("FrmCopyLabel shown, first, 20, 200", 2001, "01234567890123456789", 200);
    label("FrmCopyLabel shown, first, 40 past the edge, 100", 2001, "0123456789012345678901234567890123456789", 100);
    label("FrmCopyLabel shown, second in bold, 10, 200", 2002, "0123456789", 200);
    label("FrmCopyLabel shown, sixth, 10, 200", 2006, "0123456789", 200);
    label("FrmCopyLabel shown, sixth, two lines, 200", 2006, "01234\n6789", 200);

    start();
    for (i = 0; i < 40; i++) {
        FldScrollField(field, 1, winDown);
        FldScrollField(field, 1, winUp);
    }
    report("FldScrollField by 1, down and up, 40");
    start();
    for (i = 0; i < 40; i++) {
        FldScrollField(field, 3, winDown);
        FldScrollField(field, 3, winUp);
    }
    report("FldScrollField by 3, down and up, 40");
    start();
    for (i = 0; i < 40; i++) {
        FldScrollField(field, 8, winDown);
        FldScrollField(field, 8, winUp);
    }
    report("FldScrollField by 8, down and up, 40");
    start();
    for (i = 0; i < 1000; i++)
        FldScrollField(field, 1, winUp);
    report("FldScrollField up at the top, 1000");

    start();
    for (i = 0; i < 200; i++) {
        FldGrabFocus(other);
        FldReleaseFocus(other);
    }
    report("FldGrabFocus and FldReleaseFocus, empty, 200");
    start();
    for (i = 0; i < 200; i++) {
        FldGrabFocus(field);
        FldReleaseFocus(field);
    }
    report("FldGrabFocus and FldReleaseFocus, text, 200");
    FldGrabFocus(other);
    start();
    for (i = 0; i < 1000; i++)
        FldGrabFocus(other);
    report("FldGrabFocus of the one that has it, 1000");
    FldReleaseFocus(other);

    start();
    for (i = 0; i < 1000; i++)
        TblRedrawTable(table);
    report("TblRedrawTable, none invalid, 1000");
    start();
    for (i = 0; i < 60; i++) {
        TblMarkRowInvalid(table, 1);
        TblRedrawTable(table);
    }
    report("TblRedrawTable, a row invalid, 60");
    start();
    for (i = 0; i < 30; i++) {
        TblMarkTableInvalid(table);
        TblRedrawTable(table);
    }
    report("TblRedrawTable, four rows invalid, 30");

    FldSetTextHandle(field, 0);
    MemHandleFree(h);
    FrmEraseForm(form);
    FrmSetActiveForm(0);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
