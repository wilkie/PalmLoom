/*
 * The font and the clip a table's custom items are drawn with, as
 * PocketRace's draw a score: a table of two rows, a custom item first and
 * then after each of a number, a label, a date and a check box. Its
 * routine records the font, its bounds and the clip, and draws a 0 and a
 * gray line along its bounds' last row. Drawn with the standard font set,
 * and with the large; the font after each, and the screen. Then drawn
 * again with the line along the row under the bounds, as PocketRace draws
 * it, to tell whether the next row's items are erased first.
 */

#include "probe.h"
#include "picture.h"

#define TABLE 1901
#define ROWS 2

/* Whether the gray line goes along the row under the item's bounds, as
 * PocketRace's does, not its last. */
static Boolean below;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static Char *field(Char *p, Int32 value)
{
    *p++ = ' ';
    return probeNumber(p, value);
}

static TableType *theTable(void)
{
    FormType *form = FrmGetActiveForm();

    return FrmGetObjectPtr(form, FrmGetObjectIndex(form, TABLE));
}

static void drawItem(void *table, Int16 row, Int16 column, RectangleType *r)
{
    Char args[24], *p;
    RectangleType clip;

    p = probeNumber(args, row);
    p = field(p, column);
    number("font", args, FntGetFont());
    WinGetClip(&clip);
    p = probeNumber(probeResult, r->topLeft.x);
    p = field(p, r->topLeft.y);
    p = field(p, r->extent.x);
    p = field(p, r->extent.y);
    p = field(p, clip.topLeft.x);
    p = field(p, clip.topLeft.y);
    p = field(p, clip.extent.x);
    p = field(p, clip.extent.y);
    probe("bounds and clip", args, probeResult);
    WinDrawChars("0", 1, r->topLeft.x + 2, r->topLeft.y);
    {
        Int16 y = r->topLeft.y + r->extent.y - (below ? 0 : 1);

        WinDrawGrayLine(r->topLeft.x, y, r->topLeft.x + r->extent.x - 1, y);
    }
}

static void setUp(void)
{
    TableType *t = theTable();
    Int16 row, column;

    for (row = 0; row < ROWS; row++) {
        for (column = 0; column < 9; column += 2)
            TblSetItemStyle(t, row, column, customTableItem);
        TblSetItemStyle(t, row, 1, numericTableItem);
        TblSetItemInt(t, row, 1, 7);
        TblSetItemStyle(t, row, 3, labelTableItem);
        TblSetItemPtr(t, row, 3, "L");
        TblSetItemStyle(t, row, 5, dateTableItem);
        TblSetItemInt(t, row, 5, (Int16)((94 << 9) | (3 << 5) | 10));
        TblSetItemStyle(t, row, 7, checkboxTableItem);
        TblSetItemInt(t, row, 7, 1);
        TblSetRowUsable(t, row, true);
        TblSetRowHeight(t, row, 12);
    }
    for (column = 0; column < 9; column++)
        TblSetColumnUsable(t, column, true);
    for (column = 0; column < 9; column += 2)
        TblSetCustomDrawProcedure(t, column, drawItem);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1900);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    setUp();

    probeNote("standard");
    FntSetFont(stdFont);
    TblDrawTable(theTable());
    number("font", "after, standard", FntGetFont());
    picture("standard");

    probeNote("large");
    FntSetFont(largeFont);
    TblEraseTable(theTable());
    TblDrawTable(theTable());
    number("font", "after, large", FntGetFont());
    FntSetFont(stdFont);
    picture("large");

    probeNote("below");
    below = true;
    TblEraseTable(theTable());
    TblDrawTable(theTable());
    FntSetFont(stdFont);
    picture("below");

    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
