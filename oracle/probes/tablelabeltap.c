/*
 * Items tapped below their highlight: in the table of tabletall, of rows
 * of 11, 17, 24 and 8 pixels, the label of the row of 17 tapped 10, 11
 * and 16 rows below its top, and the row of 24's 20 below; the number
 * of the row of 17, 12 below; and in a fifth row, of 20, a popup item 15
 * below; then the label of the row of 17 selected and its row tapped 16
 * below, its highlight kept. Each tblSelect and tblExit event's row and
 * column recorded, and pictured after each. The form is tabletall's, in tablelabeltap.rcp.
 */

#include "probe.h"
#include "picture.h"

#define TABLE 1801
#define ROWS 5
#define LIST 1803

static const Char *labels[ROWS] = {"One", "Two", "Three", "Four", "Five"};
static const Int16 heights[ROWS] = {11, 17, 24, 8, 20};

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
    TblSetItemStyle(t, 4, 0, popupTriggerTableItem);
    TblSetItemPtr(t, 4, 0, FrmGetObjectPtr(FrmGetActiveForm(),
                                           FrmGetObjectIndex(FrmGetActiveForm(), LIST)));
    TblSetItemInt(t, 4, 0, 0);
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
    tap(20, 39, "10");
    tap(20, 40, "11");
    tap(20, 45, "16");
    tap(20, 66, "20");
    tap(60, 41, "number");
    tap(20, 93, "popup");
    TblSelectItem(theTable(), 1, 0);
    picture("selected");
    tap(20, 45, "kept");

    probeEnd();
    return 0;
}
