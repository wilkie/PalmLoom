/*
 * Drags, taps, keys, scroll buttons and the menu's key, made in a
 * pseudo-random order, seed 6, while the program sleeps, 14 times; then a
 * form of a popup trigger, a table, a field of lines, a scroll bar and a
 * menu comes to them late, or a form popped up over it, or a dialog. After
 * each the events there were with their first word, what the objects then
 * have, the texts by hash, and the screen by hash (picture.h).
 */

#include "probe.h"
#include "picture.h"

static MemHandle texts[3];
static Char seen[130];

static Char *put(Char *p, Int32 n)
{
    p = probeNumber(p, n);
    *p++ = ' ';
    *p = 0;
    return p;
}

static void *object(FormType *in, UInt16 id)
{
    return FrmGetObjectPtr(in, FrmGetObjectIndex(in, id));
}

static __attribute__((unused)) void ask(Int16 x, Int16 y, UInt16 after, UInt16 hold)
{
    Char args[40], ms[8];

    StrPrintF(args, "tap %d %d after %d", x, y, after);
    probeNumber(ms, hold);
    probe("pen", args, ms);
}

static __attribute__((unused)) void drag(Int16 x, Int16 y, Int16 x2, Int16 y2, UInt16 after, UInt16 during)
{
    Char args[48], ms[8];

    StrPrintF(args, "stroke %d,%d %d,%d after %d", x, y, x2, y2, after);
    probeNumber(ms, during);
    probe("pen", args, ms);
}

static __attribute__((unused)) void press(const Char *which, UInt16 after)
{
    Char args[40];

    StrPrintF(args, "press %s after %d", which, after);
    probe("button", args, "100");
}

static __attribute__((unused)) void type(const Char *text, UInt16 after)
{
    Char args[40];

    StrPrintF(args, "type %s after %d", text, after);
    probe("key", args, "0");
}

static Err load(void *table, Int16 row, Int16 column, Boolean editable, MemHandle *text, Int16 *offset, Int16 *size, FieldType *field)
{
    *text = texts[row];
    *offset = 0;
    *size = (Int16)MemHandleSize(texts[row]);
    return 0;
}

static void fill(TableType *table)
{
    Int16 row;

    for (row = 0; row < 3; row++) {
        texts[row] = MemHandleNew(20);
        StrCopy(MemHandleLock(texts[row]), row == 0 ? "gypsy" : row == 1 ? "Two words" : "");
        MemHandleUnlock(texts[row]);
        TblSetItemStyle(table, row, 0, checkboxTableItem);
        TblSetItemInt(table, row, 0, row & 1);
        TblSetItemStyle(table, row, 1, textTableItem);
        TblSetItemStyle(table, row, 2, numericTableItem);
        TblSetItemInt(table, row, 2, row * 37);
    }
    for (row = 0; row < 3; row++)
        TblSetColumnUsable(table, row, true);
    TblSetLoadDataProcedure(table, 1, load);
}

static void events(UInt32 until)
{
    EventType e;
    UInt16 error;
    Char *p = seen;
    FormType *form;

    *p = 0;
    do {
        EvtGetEvent(&e, 5);
        if (e.eType == nilEvent)
            continue;
        /* The system's own, to look at the battery: it comes by the clock. */
        if (e.eType == keyDownEvent && e.data.keyDown.chr == lowBatteryChr)
            continue;
        if (p < seen + 110 && e.eType != penMoveEvent && e.eType != ctlRepeatEvent && e.eType != sclRepeatEvent) {
            p = put(p, e.eType);
            if (e.eType >= ctlEnterEvent || e.eType == keyDownEvent)
                p = put(p, e.data.generic.datum[0]);
        }
        if (MenuHandleEvent(NULL, &e, &error))
            continue;
        if (e.eType == frmLoadEvent) {
            form = FrmInitForm(e.data.frmLoad.formID);
            FrmSetActiveForm(form);
            FldInsert(object(form, 2105), "Some text", 9);
            continue;
        }
        form = FrmGetActiveForm();
        if (e.eType == frmOpenEvent)
            FrmDrawForm(form);
        else if (e.eType == ctlSelectEvent && e.data.ctlSelect.controlID == 2009)
            FrmPopupForm(2100);
        else if (e.eType == ctlSelectEvent && (e.data.ctlSelect.controlID == 2109 || e.data.ctlSelect.controlID == 2108))
            FrmReturnToForm(0);
        else
            FrmHandleEvent(form, &e);
    } while (e.eType != nilEvent || TimGetTicks() < until);
}

static Char *text(Char *p, FieldType *field)
{
    UInt16 from, to;
    Char *t = FldGetTextPtr(field);

    FldGetSelection(field, &from, &to);
    p = put(put(put(p, FldGetInsPtPosition(field)), from), to);
    return put(p, t ? (Int32)Crc16CalcBlock(t, StrLen(t), 0) : -1);
}

static void told(const Char *what, UInt16 n, Char *p, UInt32 until)
{
    Char name[24];
    FormType *form;
    TableType *table;
    Int16 value, low, high, page, i;

    events(until);
    while ((form = FrmGetActiveForm()) != 0 && FrmGetFormId(form) != 2000)
        FrmReturnToForm(0);
    /* The insertion point's blink is not the matter here. */
    p = put(p, FrmGetFocus(form));
    FrmSetFocus(form, noFocus);
    MenuEraseStatus(NULL);
    SclGetScrollBar(object(form, 2006), &value, &low, &high, &page);
    p = put(put(put(p, value), CtlGetValue(object(form, 2003))), LstGetSelection(object(form, 2002)));
    p = text(p, object(form, 2005));
    table = object(form, 2004);
    for (i = 0; i < 3; i++) {
        p = put(p, TblGetItemInt(table, i, 0));
        p = put(p, Crc16CalcBlock(MemHandleLock(texts[i]), StrLen(MemHandleLock(texts[i])), 0));
        MemHandleUnlock(texts[i]);
        MemHandleUnlock(texts[i]);
    }
    StrCopy(p, seen);
    StrPrintF(name, "%d %s", n, what);
    probe("late", name, probeResult);
    picture(name);
}

static __attribute__((unused)) void formed(UInt16 n, UInt16 busy, UInt16 end)
{
    UInt32 until = TimGetTicks() + end;

    SysTaskDelay(busy);
    told("form", n, probeResult, until);
}

static __attribute__((unused)) void menu(UInt16 n, UInt16 busy, UInt16 end)
{
    UInt32 until = TimGetTicks() + end;

    EvtEnqueueKey(menuChr, 0, commandKeyMask);
    SysTaskDelay(busy);
    told("menu", n, probeResult, until);
}

static __attribute__((unused)) void popped(UInt16 n, UInt16 busy, UInt16 end)
{
    UInt32 until = TimGetTicks() + end;

    FrmPopupForm(2100);
    SysTaskDelay(busy);
    told("popped", n, probeResult, until);
}

static __attribute__((unused)) void dialog(UInt16 n, UInt16 busy, UInt16 end)
{
    UInt32 until = TimGetTicks() + end;
    FormType *over = FrmInitForm(2100);
    Char *p;

    FldInsert(object(over, 2105), "Some text", 9);
    FrmSetFocus(over, FrmGetObjectIndex(over, 2105));
    SysTaskDelay(busy);
    p = put(probeResult, FrmDoDialog(over));
    p = put(put(p, CtlGetValue(object(over, 2103))), LstGetSelection(object(over, 2106)));
    p = text(p, object(over, 2105));
    FrmDeleteForm(over);
    told("dialog", n, p, until);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(2000);
    FrmSetActiveForm(form);
    fill(object(form, 2004));
    FrmDrawForm(form);
    FldInsert(object(form, 2005), "Words in it, enough of them to go on for more than two of its lines.\nAnother.", 77);

    ask(11, 106, 60, 100);
    ask(42, 150, 320, 60);
    ask(15, 108, 580, 100);
    drag(98, 116, 130, 108, 840, 400);
    ask(20, 146, 2800, 100);
    ask(20, 146, 3500, 100);
    dialog(0, 190, 420);
    ask(126, 51, 60, 160);
    ask(49, 150, 500, 100);
    ask(150, 156, 2360, 100);
    ask(150, 156, 3060, 100);
    formed(1, 146, 376);
    drag(38, 9, 136, 52, 60, 200);
    ask(147, 58, 860, 100);
    type("Bc d", 1120);
    ask(150, 156, 2920, 100);
    ask(150, 156, 3620, 100);
    menu(2, 202, 432);
    type("Bc d", 60);
    ask(20, 146, 1220, 100);
    ask(20, 146, 1920, 100);
    popped(3, 32, 262);
    ask(27, 145, 60, 100);
    drag(135, 60, 111, 61, 500, 400);
    type("a", 1500);
    ask(20, 146, 3300, 100);
    ask(20, 146, 4000, 100);
    dialog(4, 240, 470);
    drag(86, 118, 101, 115, 60, 200);
    type("xyz", 860);
    drag(14, 60, 74, 69, 1060, 400);
    type("q\n", 2060);
    ask(20, 146, 3420, 100);
    ask(20, 146, 4120, 100);
    dialog(5, 252, 482);
    ask(109, 126, 60, 100);
    drag(149, 43, 129, 80, 500, 400);
    drag(9, 10, 23, 5, 1500, 400);
    ask(150, 156, 4100, 100);
    ask(150, 156, 4800, 100);
    formed(6, 320, 550);
    ask(22, 148, 60, 60);
    drag(9, 1, 22, 2, 500, 400);
    drag(23, 44, 50, 32, 1500, 400);
    ask(123, 36, 2500, 100);
    ask(150, 156, 3720, 100);
    ask(150, 156, 4420, 100);
    menu(7, 282, 512);
    ask(56, 41, 60, 60);
    ask(34, 24, 500, 160);
    ask(11, 37, 760, 60);
    ask(150, 156, 2800, 100);
    ask(150, 156, 3500, 100);
    formed(8, 190, 420);
    drag(12, 20, 114, 124, 60, 400);
    drag(122, 36, 76, 95, 1060, 400);
    drag(9, 25, 73, 72, 2060, 400);
    drag(12, 121, 65, 110, 3060, 200);
    ask(150, 156, 5460, 100);
    ask(150, 156, 6160, 100);
    formed(9, 456, 686);
    drag(17, 28, 8, 19, 60, 200);
    drag(9, 63, 4, 36, 860, 400);
    drag(15, 25, 49, 74, 1860, 200);
    ask(150, 156, 4260, 100);
    ask(150, 156, 4960, 100);
    formed(10, 336, 566);
    ask(146, 34, 60, 100);
    type("xyz", 500);
    ask(108, 63, 700, 100);
    drag(111, 68, 44, 71, 1040, 200);
    ask(20, 146, 3440, 100);
    ask(20, 146, 4140, 100);
    popped(11, 254, 484);
    drag(48, 62, 44, 66, 60, 200);
    press("up", 860);
    drag(39, 70, 27, 96, 1200, 200);
    ask(20, 146, 2960, 100);
    ask(20, 146, 3660, 100);
    popped(12, 206, 436);
    ask(26, 141, 60, 100);
    ask(45, 114, 320, 60);
    ask(20, 146, 2180, 100);
    ask(20, 146, 2880, 100);
    popped(13, 128, 358);

    FrmEraseForm(form);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
