/*
 * Rows past a table's foot: a table 66 high of a label and a number in
 * seven rows, five of 11, a sixth of 20 that runs past its foot and a
 * seventh below it; drawn, and pictured; what TblGetItemBounds,
 * TblGetLastUsableRow, TblRowUsable and TblFindRowID answer of them;
 * the sixth's label selected, and pictured; and taps on the sixth row
 * within the table and on the seventh's place, each pictured. The form
 * is in tablepartial.rcp.
 */

#include "probe.h"
#include "picture.h"

#define TABLE 1801
#define ROWS 7

static const Char *labels[ROWS] = {"One", "Two", "Three", "Four", "Five", "Six", "Seven"};
static const Int16 heights[ROWS] = {11, 11, 11, 11, 11, 20, 11};

static TableType *theTable(void)
{
    FormType *form = FrmGetActiveForm();

    return FrmGetObjectPtr(form, FrmGetObjectIndex(form, TABLE));
}

static Boolean handler(EventType *e)
{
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
        TblSetRowID(t, row, 100 + row);
    }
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

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void answers(void)
{
    TableType *t = theTable();
    RectangleType r;
    Char args[8], *p;
    Int16 row, found = -9;

    for (row = 4; row < ROWS; row++) {
        args[0] = '0' + row;
        args[1] = 0;
        MemSet(&r, sizeof r, 0);
        TblGetItemBounds(t, row, 0, &r);
        p = probeNumber(probeResult, r.topLeft.x);
        *p++ = ' ';
        p = probeNumber(p, r.topLeft.y);
        *p++ = ' ';
        p = probeNumber(p, r.extent.x);
        *p++ = ' ';
        probeNumber(p, r.extent.y);
        probe("bounds", args, probeResult);
        number("usable", args, TblRowUsable(t, row));
        number("found", args, TblFindRowID(t, 100 + row, &found) ? found : -1);
    }
    number("last usable", "", TblGetLastUsableRow(t));
}

static void tapped(const Char *name, const Char *where)
{
    probeNote(name);
    probeNumber(probeResult, 200);
    probe("pen", where, probeResult);
    events();
    picture(name);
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
    answers();
    TblSelectItem(theTable(), 5, 0);
    picture("selected");
    TblUnhighlightSelection(theTable());
    picture("none");
    tapped("sixth", "tap 20 78");
    tapped("seventh", "tap 20 90");

    probeEnd();
    return 0;
}
