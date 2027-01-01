/*
 * Drags, taps, keys, scroll buttons and the menu's key, made in a
 * pseudo-random order, seed 7, while the program sleeps, 14 times; then a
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

    ask(103, 23, 60, 60);
    ask(150, 156, 1280, 100);
    ask(150, 156, 1980, 100);
    formed(0, 38, 268);
    press("up", 60);
    ask(11, 149, 400, 160);
    press("up", 740);
    press("up", 1080);
    ask(20, 146, 2580, 100);
    ask(20, 146, 3280, 100);
    popped(1, 168, 398);
    drag(82, 111, 48, 28, 60, 200);
    drag(96, 35, 123, 59, 860, 400);
    ask(150, 156, 3020, 100);
    ask(150, 156, 3720, 100);
    menu(2, 212, 442);
    drag(56, 71, 22, 149, 60, 400);
    drag(38, 106, 14, 103, 1060, 400);
    type("xyz", 2060);
    type("\b\b", 2260);
    ask(20, 146, 3620, 100);
    ask(20, 146, 4320, 100);
    popped(3, 272, 502);
    ask(91, 120, 60, 100);
    ask(150, 156, 1660, 100);
    ask(150, 156, 2360, 100);
    formed(4, 76, 306);
    press("up", 60);
    ask(25, 71, 400, 160);
    ask(116, 74, 740, 160);
    ask(104, 107, 1080, 160);
    ask(20, 146, 2500, 100);
    ask(20, 146, 3200, 100);
    popped(5, 160, 390);
    ask(66, 57, 60, 100);
    type("\b\b", 320);
    ask(150, 156, 2120, 100);
    ask(150, 156, 2820, 100);
    formed(6, 122, 352);
    ask(73, 108, 60, 100);
    ask(40, 23, 500, 60);
    ask(150, 156, 1720, 100);
    ask(150, 156, 2420, 100);
    formed(7, 82, 312);
    press("up", 60);
    drag(47, 66, 91, 62, 400, 200);
    ask(20, 146, 2360, 100);
    ask(20, 146, 3060, 100);
    dialog(8, 146, 376);
    drag(88, 117, 85, 108, 60, 200);
    ask(97, 69, 860, 60);
    press("up", 1120);
    drag(11, 103, 98, 40, 1460, 400);
    ask(20, 146, 3620, 100);
    ask(20, 146, 4320, 100);
    dialog(9, 272, 502);
    drag(134, 67, 89, 61, 60, 200);
    type("xyz", 860);
    ask(15, 63, 1060, 160);
    ask(20, 146, 2360, 100);
    ask(20, 146, 3060, 100);
    popped(10, 146, 376);
    ask(76, 68, 60, 100);
    ask(20, 146, 1480, 100);
    ask(20, 146, 2180, 100);
    dialog(11, 58, 288);
    ask(46, 57, 60, 160);
    type("\b\b", 320);
    drag(5, 21, 16, 28, 520, 400);
    ask(150, 156, 2680, 100);
    ask(150, 156, 3380, 100);
    formed(12, 178, 408);
    ask(36, 63, 60, 100);
    drag(121, 121, 124, 90, 320, 200);
    ask(127, 108, 1120, 100);
    ask(20, 146, 2540, 100);
    ask(20, 146, 3240, 100);
    dialog(13, 164, 394);

    FrmEraseForm(form);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
