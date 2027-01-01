/*
 * Drags, taps, keys, scroll buttons and the menu's key, made in a
 * pseudo-random order, seed 8, while the program sleeps, 14 times; then a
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

    type("q\n", 60);
    type("a", 260);
    ask(150, 156, 1620, 100);
    ask(150, 156, 2320, 100);
    formed(0, 72, 302);
    drag(53, 101, 63, 77, 60, 400);
    drag(64, 39, 28, 36, 1060, 400);
    ask(18, 97, 2060, 60);
    press("up", 2500);
    ask(150, 156, 4440, 100);
    ask(150, 156, 5140, 100);
    menu(1, 354, 584);
    drag(35, 28, 41, 24, 60, 400);
    ask(150, 156, 2220, 100);
    ask(150, 156, 2920, 100);
    formed(2, 132, 362);
    ask(34, 68, 60, 160);
    ask(128, 130, 400, 160);
    drag(43, 106, 14, 110, 660, 200);
    ask(20, 146, 2620, 100);
    ask(20, 146, 3320, 100);
    popped(3, 172, 402);
    drag(50, 34, 64, 51, 60, 400);
    ask(150, 156, 2020, 100);
    ask(150, 156, 2720, 100);
    formed(4, 112, 342);
    type("a", 60);
    type("Bc d", 260);
    drag(107, 65, 147, 113, 460, 200);
    type("q\n", 1260);
    ask(20, 146, 2620, 100);
    ask(20, 146, 3320, 100);
    dialog(5, 172, 402);
    press("up", 60);
    drag(37, 2, 60, 9, 400, 400);
    type("q\n", 1400);
    drag(44, 18, 14, 35, 1600, 400);
    ask(150, 156, 4200, 100);
    ask(150, 156, 4900, 100);
    menu(6, 330, 560);
    ask(10, 112, 60, 100);
    ask(20, 146, 1280, 100);
    ask(20, 146, 1980, 100);
    popped(7, 38, 268);
    ask(150, 46, 60, 60);
    ask(20, 146, 1560, 100);
    ask(20, 146, 2260, 100);
    popped(8, 66, 296);
    press("up", 60);
    ask(150, 156, 1560, 100);
    ask(150, 156, 2260, 100);
    menu(9, 66, 296);
    drag(54, 8, 59, 8, 60, 200);
    ask(7, 61, 860, 60);
    ask(150, 156, 2080, 100);
    ask(150, 156, 2780, 100);
    menu(10, 118, 348);
    type("Bc d", 60);
    ask(5, 150, 260, 100);
    drag(36, 151, 36, 143, 600, 400);
    drag(60, 140, 66, 141, 1600, 400);
    ask(150, 156, 3760, 100);
    ask(150, 156, 4460, 100);
    formed(11, 286, 516);
    press("down", 60);
    ask(81, 116, 400, 100);
    ask(148, 58, 740, 160);
    ask(150, 156, 2040, 100);
    ask(150, 156, 2740, 100);
    formed(12, 114, 344);
    ask(20, 12, 60, 160);
    ask(113, 88, 400, 100);
    drag(98, 19, 113, 21, 840, 400);
    ask(110, 49, 1840, 160);
    ask(150, 156, 3340, 100);
    ask(150, 156, 4040, 100);
    formed(13, 244, 474);

    FrmEraseForm(form);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
