/*
 * A table 60 wide and 39 high whose columns are 70 wide and whose rows are
 * 44: labels wider than their column, beginning left of the table, and
 * custom items whose routine draws a line across the display and says the
 * clip it is called with. Drawn by TblDrawTable, and its rows redrawn by
 * TblRedrawTable, with no clip set and with one the program set across
 * the table's edge; after each, the clip and the display (picture.h).
 */

#include "probe.h"
#include "picture.h"

static const Char *said;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void clip(const Char *function, const Char *args)
{
    RectangleType r;
    Char *p;

    WinGetClip(&r);
    p = probeNumber(probeResult, r.topLeft.x);
    *p++ = ' ';
    p = probeNumber(p, r.topLeft.y);
    *p++ = ' ';
    p = probeNumber(p, r.extent.x);
    *p++ = ' ';
    probeNumber(p, r.extent.y);
    probe(function, args, probeResult);
}

static void custom(void *table, Int16 row, Int16 column, RectangleType *bounds)
{
    if (row == 0)
        clip("clip in the routine", said);
    WinDrawLine(0, bounds->topLeft.y + 2, 159, bounds->topLeft.y + 4);
}

static void after(const Char *name)
{
    clip("clip after", name);
    WinResetClip();
    picture(name);
    WinEraseWindow();
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;
    TableType *table;
    RectangleType r;
    UInt16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(3400);
    table = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 3401));
    for (i = 0; i < 4; i++) {
        TblSetItemStyle(table, i, 0, labelTableItem);
        TblSetItemPtr(table, i, 0, "A label too wide");
        TblSetItemStyle(table, i, 1, customTableItem);
    }
    TblSetCustomDrawProcedure(table, 1, custom);
    TblSetColumnUsable(table, 0, true);
    TblSetColumnUsable(table, 1, true);
    FrmSetActiveForm(form);
    said = "FrmDrawForm";
    FrmDrawForm(form);
    after("FrmDrawForm");

    probeNote("no clip");
    said = "TblDrawTable";
    TblDrawTable(table);
    after("TblDrawTable");
    said = "TblRedrawTable";
    TblMarkTableInvalid(table);
    TblRedrawTable(table);
    after("TblRedrawTable");
    said = "TblRedrawTable, nothing invalid";
    TblRedrawTable(table);
    after("TblRedrawTable, nothing invalid");

    probeNote("a clip");
    RctSetRectangle(&r, 60, 50, 80, 100);
    said = "TblDrawTable, clipped";
    WinSetClip(&r);
    TblDrawTable(table);
    after("TblDrawTable, clipped");
    said = "TblRedrawTable, clipped";
    TblMarkTableInvalid(table);
    WinSetClip(&r);
    TblRedrawTable(table);
    after("TblRedrawTable, clipped");
    number("rows shown", "", TblGetLastUsableRow(table));

    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
