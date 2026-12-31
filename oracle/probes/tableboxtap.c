/*
 * More kinds of item tapped below their highlight: in the table of
 * tablelabeltap, every row of 20 pixels, a checkbox 10 and 11 below its
 * row's top, then a date and an item the program draws, and a
 * label whose font is the large one, of 14 pixels, tapped 10, 11, 13 and
 * 14 below. Each tblSelect and tblExit event's row and column recorded,
 * the row the
 * pen went down at, the checkbox's value, and a picture after each.
 */

#include "probe.h"
#include "picture.h"

#define TABLE 1801
#define ROWS 5
#define LIST 1803

static const Char *labels[ROWS] = {"One", "Two", "Three", "Four", "Five"};
static const Int16 heights[ROWS] = {20, 20, 20, 20, 10};

static TableType *theTable(void)
{
    FormType *form = FrmGetActiveForm();

    return FrmGetObjectPtr(form, FrmGetObjectIndex(form, TABLE));
}

static Boolean handler(EventType *e)
{
    if (e->eType == tblSelectEvent) {
        probeNumber(probeResult, e->data.tblSelect.row * 10 + e->data.tblSelect.column);
        probe("select", "row, column", probeResult);
    }
    if (e->eType == tblExitEvent) {
        probeNumber(probeResult, e->data.tblExit.row * 10 + e->data.tblExit.column);
        probe("exit", "row, column", probeResult);
    }
    return false;
}

static void drawn(void *table, Int16 row, Int16 column, RectangleType *bounds)
{
    WinDrawChars("own", 3, bounds->topLeft.x, bounds->topLeft.y);
}

static void setUp(void)
{
    TableType *t = theTable();
    Int16 row;

    for (row = 0; row < ROWS; row++) {
        TblSetItemStyle(t, row, 0, labelTableItem);
        TblSetItemPtr(t, row, 0, (void *)labels[row]);
        TblSetItemStyle(t, row, 1, numericTableItem);
        TblSetItemInt(t, row, 1, row * 7);
        TblSetRowHeight(t, row, heights[row]);
        TblSetRowUsable(t, row, true);
    }
    TblSetItemStyle(t, 0, 1, checkboxTableItem);
    TblSetItemInt(t, 0, 1, 0);
    TblSetItemStyle(t, 1, 1, dateTableItem);
    TblSetItemInt(t, 1, 1, 0x3021);
    TblSetItemStyle(t, 2, 1, customTableItem);
    TblSetCustomDrawProcedure(t, 1, drawn);
    TblSetItemFont(t, 3, 0, largeFont);
    TblSetColumnUsable(t, 0, true);
    TblSetColumnUsable(t, 1, true);
}

/* Events taken until the pen is up and the queue is quiet. */
static void events(void)
{
    EventType e;
    Int16 quiet = 0, i, x, y;
    Boolean down;

    for (i = 0; i < 400 && quiet < 20; i++) {
        EvtGetEvent(&e, 2);
        EvtGetPen(&x, &y, &down);
        if (e.eType == nilEvent) {
            if (!down)
                quiet++;
            continue;
        }
        quiet = 0;
        if (e.eType == penDownEvent) {
            probeNumber(probeResult, e.screenY);
            probe("down", "row", probeResult);
        }
        if (e.eType == frmLoadEvent) {
            FormType *form = FrmInitForm(e.data.frmLoad.formID);
            FrmSetActiveForm(form);
            FrmSetEventHandler(form, handler);
        } else if (e.eType == frmOpenEvent) {
            setUp();
            FrmDrawForm(FrmGetActiveForm());
        } else {
            FrmDispatchEvent(&e);
        }
    }
}

/* An item tapped at x, y, then the selection let go of. */
static void tap(Int16 x, Int16 y, const Char *name)
{
    Char args[16];

    StrPrintF(args, "tap %d %d", x, y);
    probeNote(name);
    probeNumber(probeResult, 200);
    probe("pen", args, probeResult);
    events();
    picture(name);
    TblUnhighlightSelection(theTable());
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    FrmGotoForm(1800);
    events();
    picture("open");
    tap(55, 28, "box 10");
    probeNumber(probeResult, TblGetItemInt(theTable(), 0, 1));
    probe("box", "10", probeResult);
    tap(55, 29, "box 11");
    probeNumber(probeResult, TblGetItemInt(theTable(), 0, 1));
    probe("box", "11", probeResult);
    tap(60, 48, "date 10");
    tap(60, 49, "date 11");
    tap(60, 68, "own 10");
    tap(60, 69, "own 11");
    tap(20, 88, "large 10");
    tap(20, 89, "large 11");
    tap(20, 91, "large 13");
    tap(20, 92, "large 14");

    probeEnd();
    return 0;
}
