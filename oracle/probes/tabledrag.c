/*
 * Tables under a dragged pen: `tables`'s table, set up as it is there,
 * and the pen put down on an item and lifted elsewhere, strokes the host
 * draws (oracle/host/record.lua), each held at its ends: a label dragged
 * below the table, and to the row below it; a label dragged off and back;
 * the checkbox dragged off; the number and the custom item dragged off;
 * then a label tapped and one dragged off it. Every event recorded and
 * dispatched, the moves only counted; after each, the selection and the
 * screen by hash. The form is tables.rcp's.
 */

#define ALLOW_ACCESS_TO_INTERNALS_OF_WINDOWS
#include "probe.h"
#include "picture.h"

#define TABLE 1801
#define ROWS 6
#define COLUMNS 5

static const Char *labels[ROWS] = {"One", "Two", "Three", "Four", "Five", "Six"};

static TableType *theTable(void)
{
    FormType *form = FrmGetActiveForm();

    return FrmGetObjectPtr(form, FrmGetObjectIndex(form, TABLE));
}

static void bounds(const Char *function, const Char *args, const RectangleType *r)
{
    Char *p = probeNumber(probeResult, r->topLeft.x);

    *p++ = ' ';
    p = probeNumber(p, r->topLeft.y);
    *p++ = ' ';
    p = probeNumber(p, r->extent.x);
    *p++ = ' ';
    probeNumber(p, r->extent.y);
    probe(function, args, probeResult);
}

static void cell(Char *out, const Char *what, Int16 row, Int16 column)
{
    StrCopy(out, what);
    out += StrLen(out);
    *out++ = ' ';
    out = probeNumber(out, row);
    *out++ = ' ';
    probeNumber(out, column);
}


static Boolean handler(EventType *e)
{
    return false;
}

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

/* The custom column: where it is asked to draw, recorded, and the row's
 * number drawn there. */
static void drawItem(void *table, Int16 row, Int16 column, RectangleType *r)
{
    Char args[24], text[8];

    cell(args, "custom", row, column);
    bounds("draw", args, r);
    number("font", args, FntGetFont());
    StrCopy(text, "#");
    probeNumber(text + 1, row);
    WinDrawChars(text, StrLen(text), r->topLeft.x + 2, r->topLeft.y);
}

static void setUp(void)
{
    TableType *t = theTable();
    Int16 row, column;

    for (row = 0; row < ROWS; row++) {
        TblSetItemStyle(t, row, 0, checkboxTableItem);
        TblSetItemInt(t, row, 0, row % 2);
        TblSetItemStyle(t, row, 1, labelTableItem);
        TblSetItemPtr(t, row, 1, (void *)labels[row]);
        TblSetItemStyle(t, row, 2, numericTableItem);
        TblSetItemInt(t, row, 2, row * 7);
        TblSetItemStyle(t, row, 3, dateTableItem);
        TblSetItemInt(t, row, 3, row == 5 ? -1 : (Int16)((94 << 9) | ((row + 1) << 5) | (row + 10)));
        TblSetItemStyle(t, row, 4, customTableItem);
        TblSetRowUsable(t, row, true);
        TblSetRowID(t, row, 100 + row);
        TblSetRowData(t, row, 1000L * row);
    }
    for (column = 0; column < COLUMNS; column++)
        TblSetColumnUsable(t, column, true);
    TblSetCustomDrawProcedure(t, 4, drawItem);
}

static void named(Char *out, const Char *what, Int32 n)
{
    StrCopy(out, what);
    out += StrLen(out);
    *out++ = ' ';
    probeNumber(out, n);
}

static Char *field(Char *p, Int32 value)
{
    *p++ = ' ';
    return probeNumber(p, value);
}

/* An object's pointer, by name: the form's object of that id, or other. */
static Char *pointer(Char *p, UInt16 id, const void *object)
{
    FormType *form = FrmGetActiveForm();
    const void *ours = form ? FrmGetObjectPtr(form, FrmGetObjectIndex(form, id)) : 0;

    StrCopy(p, object == ours ? " its object" : " other");
    return p + StrLen(p);
}

/* A window by name: the active form's, nil, or other. */
static Char *window(Char *p, WinHandle w)
{
    FormType *form = FrmGetActiveForm();

    StrCopy(p, !w ? " nil" : form && w == FrmGetWindowHandle(form) ? " the form's" : " other");
    return p + StrLen(p);
}

/* An event as what its type says of it: its type, whether the pen is down
 * and where, and its data's fields, pointers by name. The bytes it does
 * not say are left as they were on the system's stack, which differs
 * between the ROMs, and are not recorded. */
static void describe(const EventType *e)
{
    Char *p = probeNumber(probeResult, e->eType);

    /* A popup's event is its type and its data: the rest is as the
     * system's stack left it, which differs between the ROMs. */
    if (e->eType == popSelectEvent) {
        p = field(p, e->data.popSelect.controlID);
        p = pointer(p, e->data.popSelect.controlID, e->data.popSelect.controlP);
        p = field(p, e->data.popSelect.listID);
        p = pointer(p, e->data.popSelect.listID, e->data.popSelect.listP);
        p = field(p, e->data.popSelect.selection);
        field(p, e->data.popSelect.priorSelection);
        return;
    }
    /* So is a table's selection: one made for a checkbox has stack where
     * the pen's fields are. */
    if (e->eType == tblSelectEvent) {
        p = field(p, e->data.tblSelect.tableID);
        p = pointer(p, e->data.tblSelect.tableID, e->data.tblSelect.pTable);
        p = field(p, e->data.tblSelect.row);
        field(p, e->data.tblSelect.column);
        return;
    }

    p = field(p, e->penDown);
    p = field(p, e->screenX);
    p = field(p, e->screenY);
    switch (e->eType) {
    case penDownEvent:
        p = field(p, e->tapCount);
        break;
    case penUpEvent:
        p = field(p, e->data.penUp.start.x);
        p = field(p, e->data.penUp.start.y);
        p = field(p, e->data.penUp.end.x);
        p = field(p, e->data.penUp.end.y);
        break;
    case ctlEnterEvent:
    case ctlExitEvent:
        p = field(p, e->tapCount);
        p = field(p, e->data.ctlEnter.controlID);
        p = pointer(p, e->data.ctlEnter.controlID, e->data.ctlEnter.pControl);
        break;
    case ctlSelectEvent:
        p = field(p, e->data.ctlSelect.controlID);
        p = pointer(p, e->data.ctlSelect.controlID, e->data.ctlSelect.pControl);
        p = field(p, e->data.ctlSelect.on);
        break;
    case ctlRepeatEvent:
        p = field(p, e->data.ctlRepeat.controlID);
        p = pointer(p, e->data.ctlRepeat.controlID, e->data.ctlRepeat.pControl);
        break;
    case popSelectEvent:
        p = field(p, e->data.popSelect.controlID);
        p = pointer(p, e->data.popSelect.controlID, e->data.popSelect.controlP);
        p = field(p, e->data.popSelect.listID);
        p = pointer(p, e->data.popSelect.listID, e->data.popSelect.listP);
        p = field(p, e->data.popSelect.selection);
        p = field(p, e->data.popSelect.priorSelection);
        break;
    case tblEnterEvent:
    case tblSelectEvent:
    case tblExitEvent:
        p = field(p, e->data.tblEnter.tableID);
        p = pointer(p, e->data.tblEnter.tableID, e->data.tblEnter.pTable);
        p = field(p, e->data.tblEnter.row);
        p = field(p, e->data.tblEnter.column);
        break;
    case lstEnterEvent:
        p = field(p, e->tapCount);
        p = field(p, e->data.lstEnter.listID);
        p = pointer(p, e->data.lstEnter.listID, e->data.lstEnter.pList);
        break;
    case lstSelectEvent:
        p = field(p, e->data.lstSelect.listID);
        p = pointer(p, e->data.lstSelect.listID, e->data.lstSelect.pList);
        p = field(p, e->data.lstSelect.selection);
        break;
    case frmLoadEvent:
    case frmOpenEvent:
    case frmTitleEnterEvent:
    case frmTitleSelectEvent:
        p = field(p, e->tapCount);
        p = field(p, e->data.frmLoad.formID);
        break;
    case winEnterEvent:
    case winExitEvent:
        p = window(p, e->data.winEnter.enterWindow);
        p = window(p, e->data.winEnter.exitWindow);
        break;
    default:
        *p++ = ' ';
        probeHex(p, (const UInt8 *)&e->data, 16);
    }
}

/* Takes events until the pen is up and twenty nil events have come,
 * recording the rest and dispatching them. */
static void events(const Char *name)
{
    EventType e;
    Char args[48];
    Int16 n = 0, quiet = 0, i;
    Int16 x, y;
    Boolean down;

    for (i = 0; i < 400 && quiet < 20; i++) {
        MemSet(&e, sizeof e, 0xAA);
        EvtGetEvent(&e, 2);
        EvtGetPen(&x, &y, &down);
        if (e.eType == nilEvent) {
            if (!down)
                quiet++;
            continue;
        }
        quiet = 0;
        if (e.eType == penMoveEvent) {
            FrmDispatchEvent(&e);
            continue;
        }
        named(args, name, n++);
        if (e.eType == tblExitEvent) {
            /* Its pen and point are what was left in the queue. */
            EventType shown = e;

            shown.penDown = 0;
            shown.screenX = shown.screenY = 0;
            describe(&shown);
        } else
            describe(&e);
        probe("event", args, probeResult);
        if (e.eType == frmLoadEvent) {
            FormType *form = FrmInitForm(e.data.frmLoad.formID);
            FrmSetActiveForm(form);
            FrmSetEventHandler(form, handler);
        } else if (e.eType == frmOpenEvent) {
            setUp();
            FrmDrawForm(FrmGetActiveForm());
        } else {
            number("dispatched", args, FrmDispatchEvent(&e));
        }
    }
    number("events", name, n);
}

static void ask(Int16 x, Int16 y, Int32 after)
{
    Char args[40];
    Char *p;

    StrCopy(args, "tap ");
    p = probeNumber(args + 4, x);
    *p++ = ' ';
    p = probeNumber(p, y);
    if (after) {
        StrCopy(p, " after ");
        probeNumber(p + 7, after);
    }
    probeNumber(probeResult, 200);
    probe("pen", args, probeResult);
}

static void selection(const Char *name)
{
    TableType *t = theTable();
    Int16 row = -9, column = -9;
    Char args[32];

    number("selected", name, TblGetSelection(t, &row, &column));
    cell(args, name, row, column);
    number("selection", args, 0);
    number("checked", name, TblGetItemInt(t, 0, 0));
}

static void drag(const Char *name, const Char *points)
{
    Char args[64];

    probeNote(name);
    StrCopy(args, "stroke ");
    StrCat(args, points);
    StrCat(args, " after 100");
    probe("pen", args, "600");
    events(name);
    picture(name);
    selection(name);
}

static void tap(const Char *name, Int16 x, Int16 y)
{
    probeNote(name);
    ask(x, y, 0);
    events(name);
    picture(name);
    selection(name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    probeNote("open");
    FrmGotoForm(1800);
    events("open");
    picture("open");

    drag("label below", "30,45 30,100");
    drag("label down", "30,45 30,67");
    drag("label off and back", "30,45 30,100 30,46");
    drag("checkbox off", "5,23 60,100");
    drag("number off", "60,56 60,120");
    drag("custom off", "140,23 140,120");
    tap("label", 30, 45);
    drag("label then off", "30,34 100,120");

    probeEnd();
    return 0;
}
