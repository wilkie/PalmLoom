/*
 * A selection of items in other fonts: as tabletall, a table of a label
 * and a number in four rows, of 17, 17, 24 and 11 pixels, the first's
 * items in the bold font, the second's and the third's in the large,
 * the fourth's in the large bold; each item selected in turn with
 * TblSelectItem, and pictured, and the label of the first row tapped,
 * and pictured. The form is in tablefonts.rcp.
 */

#include "probe.h"
#include "picture.h"

#define TABLE 1801
#define ROWS 4

static const Char *labels[ROWS] = {"One", "Two", "Three", "Four"};
static const Int16 heights[ROWS] = {17, 17, 24, 11};
static const FontID fonts[ROWS] = {boldFont, largeFont, largeFont, largeBoldFont};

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
        TblSetItemFont(t, row, 0, fonts[row]);
        TblSetItemFont(t, row, 1, fonts[row]);
        TblSetRowHeight(t, row, heights[row]);
        TblSetRowUsable(t, row, true);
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

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    Char name[16];
    Int16 row, column;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    FrmGotoForm(1800);
    events();
    picture("open");
    for (row = 0; row < ROWS; row++)
        for (column = 0; column < 2; column++) {
            TblSelectItem(theTable(), row, column);
            name[0] = 'r';
            name[1] = '0' + row;
            name[2] = '0' + column;
            name[3] = 0;
            picture(name);
        }
    TblUnhighlightSelection(theTable());
    picture("none");

    probeNote("tap");
    probeNumber(probeResult, 200);
    probe("pen", "tap 20 24", probeResult);
    events();
    picture("tapped");

    probeEnd();
    return 0;
}
