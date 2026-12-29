/*
 * As drawelsewhere, of a table and a scroll bar: drawn, erased, their
 * rows marked and drawn again, an item selected and let go, a bar's value
 * set, with drawing set to a window off the screen, erased or black; after each the
 * display pictured (picture.h), and that window copied over it and
 * pictured. Then LstHandleEvent of one list and another's lstEnterEvent,
 * the pen held in the first by the host, and in the second: what it
 * answers, both lists' selections, and the event it queues.
 */

#include "probe.h"
#include "picture.h"

static FormType *form;
static WinHandle other;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void *object(UInt16 id)
{
    return FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
}

static void begin(void)
{
    WinSetDrawWindow(FrmGetWindowHandle(form));
    FrmDrawForm(form);
    WinSetDrawWindow(other);
    WinEraseWindow();
}

static void end(const Char *name)
{
    RectangleType r;
    Char args[80];
    WinHandle drawing = WinGetDrawWindow();

    probe("draws in", name, drawing == other ? "the other" : "not the other");
    picture(name);
    StrCopy(args, name);
    StrCat(args, ", other");
    RctSetRectangle(&r, 0, 0, 160, 160);
    WinCopyRectangle(other, WinGetDisplayWindow(), &r, 0, 0, winPaint);
    picture(args);
}

/* The text of the table's text items, its own handle and its record's. */
static Err load(void *table, Int16 row, Int16 column, Boolean editing,
    MemHandle *text, Int16 *offset, Int16 *size, FieldType *field)
{
    MemHandle h = MemHandleNew(8);

    StrCopy(MemHandleLock(h), "Words");
    MemHandleUnlock(h);
    *text = h;
    *offset = 0;
    *size = 8;
    return errNone;
}

/* As begin, that window black. */
static void beginBlack(void)
{
    RectangleType r;

    begin();
    RctSetRectangle(&r, 0, 0, 160, 160);
    WinDrawRectangle(&r, 0);
}

/* The pen put down by the host at a point, held, and the event of the list
 * `from` handled by `list`. */
static void entered(const Char *name, ListType *list, ListType *from, Int16 x, Int16 y)
{
    EventType event;
    Char args[80], *p;
    Int16 px, py;
    Boolean down = false;
    UInt16 i;

    StrCopy(args, "tap ");
    p = probeNumber(args + 4, x);
    *p++ = ' ';
    p = probeNumber(p, y);
    StrCopy(p, " after 300");
    probe("pen", args, "500");
    for (i = 0; i < 100 && !down; i++) {
        SysTaskDelay(1);
        EvtGetPen(&px, &py, &down);
    }
    number("down", name, down);
    MemSet(&event, sizeof event, 0);
    event.eType = lstEnterEvent;
    event.penDown = true;
    event.screenX = x;
    event.screenY = y;
    event.data.lstEnter.listID = from == object(3203) ? 3203 : 3204;
    event.data.lstEnter.pList = from;
    event.data.lstEnter.selection = 7;
    number("usable, visible", name, list->attr.usable * 2 + list->attr.visible);
    number("LstHandleEvent", name, LstHandleEvent(list, &event));
    number("selection of the first", name, LstGetSelection((ListType *)object(3203)));
    number("selection of the second", name, LstGetSelection((ListType *)object(3204)));
    for (i = 0; i < 10; i++) {
        EvtGetEvent(&event, 5);
        if (event.eType != lstSelectEvent && event.eType != lstExitEvent)
            continue;
        p = probeNumber(probeResult, event.eType);
        *p++ = ' ';
        p = probeNumber(p, event.data.lstSelect.listID);
        *p++ = ' ';
        p = probeNumber(p, event.data.lstSelect.pList == list);
        *p++ = ' ';
        /* An exit's is nothing the system sets. */
        probeNumber(p, event.eType == lstSelectEvent ? event.data.lstSelect.selection : 0);
        probe("event", name, probeResult);
    }
    picture(name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const Char *names[] = { "One", "Two", "Three", "Four" };
    TableType *table;
    ScrollBarType *bar;
    ListType *first, *second;
    UInt16 error, i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(3200);
    table = object(3201);
    bar = object(3202);
    first = object(3203);
    second = object(3204);
    for (i = 0; i < 4; i++) {
        TblSetItemStyle(table, i, 0, checkboxTableItem);
        TblSetItemInt(table, i, 0, i & 1);
        TblSetItemStyle(table, i, 1, labelTableItem);
        TblSetItemPtr(table, i, 1, (void *)names[i]);
        TblSetItemStyle(table, i, 2, numericTableItem);
        TblSetItemInt(table, i, 2, 100 + i);
    }
    for (i = 0; i < 3; i++)
        TblSetColumnUsable(table, i, true);
    FrmSetActiveForm(form);
    other = WinCreateOffscreenWindow(160, 160, screenFormat, &error);

    probeNote("table");
    begin();
    TblDrawTable(table);
    end("TblDrawTable");
    begin();
    TblMarkRowInvalid(table, 1);
    TblRedrawTable(table);
    end("TblRedrawTable");
    begin();
    TblSelectItem(table, 2, 1);
    end("TblSelectItem");
    WinSetDrawWindow(other);
    WinEraseWindow();
    TblUnhighlightSelection(table);
    end("TblUnhighlightSelection");
    begin();
    TblEraseTable(table);
    end("TblEraseTable");

    probeNote("over black");
    beginBlack();
    TblDrawTable(table);
    end("TblDrawTable over black");
    beginBlack();
    TblMarkRowInvalid(table, 1);
    TblRedrawTable(table);
    end("TblRedrawTable over black");
    TblSetItemStyle(table, 0, 2, dateTableItem);
    TblSetItemInt(table, 0, 2, -1);
    TblSetItemStyle(table, 1, 2, dateTableItem);
    TblSetItemInt(table, 1, 2, (94 << 9) | (6 << 5) | 5);
    TblSetItemStyle(table, 2, 2, textTableItem);
    TblSetItemStyle(table, 3, 2, timeTableItem);
    TblSetLoadDataProcedure(table, 2, load);
    TblSetColumnSpacing(table, 1, 5);
    beginBlack();
    TblDrawTable(table);
    end("dates and text over black");
    beginBlack();
    TblMarkTableInvalid(table);
    TblRedrawTable(table);
    end("dates and text redrawn over black");
    TblEraseTable(table);

    probeNote("scroll bar");
    begin();
    SclDrawScrollBar(bar);
    end("SclDrawScrollBar");
    begin();
    SclSetScrollBar(bar, 12, 0, 20, 4);
    end("SclSetScrollBar");
    begin();
    SclSetScrollBar(bar, 0, 0, 0, 4);
    end("SclSetScrollBar, nothing to scroll");

    probeNote("lists");
    WinSetDrawWindow(FrmGetWindowHandle(form));
    FrmDrawForm(form);
    entered("the first, its own", first, first, 10, 90);
    entered("the first, the second's, pen in the first", first, second, 10, 100);
    entered("the first, the second's, pen in the second", first, second, 90, 90);
    entered("the second, the first's, pen in the second", second, first, 90, 100);

    WinDeleteWindow(other, false);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
