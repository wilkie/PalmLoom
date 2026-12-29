/*
 * A table's check box, label, number, date, popup, custom item and text
 * with a note, each with the pen put down on it by the host and held,
 * pictured (picture.h) while it is; slid off, pictured, and lifted there;
 * and slid off, back on, pictured, and lifted, but the popup, whose list
 * that would open. The table's and controls' events that follow, in
 * order, and what a table's say.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

static FormType *form;

static MemHandle text;

static Err load(void *table, Int16 row, Int16 column, Boolean editing,
    MemHandle *handle, Int16 *offset, Int16 *size, FieldType *field)
{
    *handle = text;
    *offset = 0;
    *size = 8;
    return errNone;
}

static void custom(void *table, Int16 row, Int16 column, RectangleType *bounds)
{
    WinDrawChars("Custom", 6, bounds->topLeft.x + 4, bounds->topLeft.y);
}

static void run(const Char *name, const Char *stroke, const Char *length)
{
    EventType event;
    UInt32 until = TimGetTicks() + 270;
    Boolean handled;
    Char *p;

    probe("pen", stroke, length);
    while (TimGetTicks() < until) {
        EvtGetEvent(&event, 5);
        handled = FrmHandleEvent(form, &event);
        if (event.eType != tblEnterEvent && event.eType != tblSelectEvent && event.eType != tblExitEvent
            && event.eType != ctlExitEvent)
            continue;
        p = probeNumber(probeResult, event.eType);
        if (event.eType != ctlExitEvent) {
            *p++ = ' ';
            p = probeNumber(p, event.data.tblEnter.row);
            *p++ = ' ';
            p = probeNumber(p, event.data.tblEnter.column);
        }
        *p++ = ' ';
        probeNumber(p, handled);
        probe("event", name, probeResult);
    }
}

/* The pen held on an item at a point, then slid to the form's foot. */
static void item(const Char *name, const Char *point, Boolean back)
{
    Char stroke[80], what[40];

    StrCopy(stroke, "stroke ");
    StrCat(stroke, point);
    StrCat(stroke, " ");
    StrCat(stroke, point);
    StrCat(stroke, " 80,140 80,140 after 300");
    StrCopy(what, name);
    StrCat(what, " held");
    pictureLater(what, 450);
    StrCopy(what, name);
    StrCat(what, " off");
    pictureLater(what, 1300);
    StrCopy(what, name);
    StrCat(what, " off, lifted");
    run(what, stroke, "1500");
    picture(what);

    if (!back)
        return;
    StrCopy(stroke, "stroke ");
    StrCat(stroke, point);
    StrCat(stroke, " 80,140 80,140 ");
    StrCat(stroke, point);
    StrCat(stroke, " ");
    StrCat(stroke, point);
    StrCat(stroke, " after 300");
    StrCopy(what, name);
    StrCat(what, " back");
    pictureLater(what, 2050);
    StrCopy(what, name);
    StrCat(what, " back, lifted");
    run(what, stroke, "1500");
    picture(what);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    TableType *table;
    UInt16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    text = MemHandleNew(8);
    StrCopy(MemHandleLock(text), "Words");
    MemHandleUnlock(text);
    form = FrmInitForm(3600);
    table = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 3601));
    for (i = 0; i < 4; i++) {
        TblSetItemStyle(table, i, 0, checkboxTableItem);
        TblSetItemInt(table, i, 0, i & 1);
        TblSetItemStyle(table, i, 1, labelTableItem);
        TblSetItemPtr(table, i, 1, "Label");
        TblSetItemStyle(table, i, 2, numericTableItem);
        TblSetItemInt(table, i, 2, 100 + i);
    }
    TblSetItemStyle(table, 1, 2, dateTableItem);
    TblSetItemInt(table, 1, 2, (94 << 9) | (6 << 5) | 5);
    TblSetItemStyle(table, 2, 1, popupTriggerTableItem);
    TblSetItemInt(table, 2, 1, 1);
    TblSetItemPtr(table, 2, 1, FrmGetObjectPtr(form, FrmGetObjectIndex(form, 3602)));
    TblSetItemStyle(table, 2, 2, customTableItem);
    TblSetItemStyle(table, 3, 2, textWithNoteTableItem);
    TblSetCustomDrawProcedure(table, 2, custom);
    TblSetLoadDataProcedure(table, 2, load);
    for (i = 0; i < 3; i++)
        TblSetColumnUsable(table, i, true);
    TblSetRowHeight(table, 1, 16);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    picture("drawn");

    item("check box", "5,25", true);
    item("label", "50,25", true);
    item("number", "110,25", true);
    item("date", "110,36", true);
    item("popup", "50,52", false);
    item("popup's left", "20,52", false);
    item("custom", "110,52", true);
    item("note", "134,63", true);

    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
