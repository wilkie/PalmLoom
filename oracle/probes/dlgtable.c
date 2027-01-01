/*
 * FrmDoDialog of a form with a table whose items call the program to be
 * drawn: a custom item's routine, and a text item's to load it; with a
 * handler of the form's and without. Each routine told as it is called,
 * the draw window and the active form then, and the insertion point; the
 * screen by hash while the dialog waits, and after; what it answers.
 */

#include "probe.h"
#include "picture.h"

static MemHandle text;
static UInt16 drawn;
static FormType *under;

static void tell(const Char *what, Int16 row)
{
    Char name[24];
    Char *p = probeResult;

    StrPrintF(name, "%d %s", drawn++, what);
    p = probeNumber(p, row);
    *p++ = ' ';
    p = probeNumber(p, WinGetDrawWindow() == (WinHandle) FrmGetActiveForm());
    *p++ = ' ';
    p = probeNumber(p, WinGetActiveWindow() == (WinHandle) FrmGetActiveForm());
    *p++ = ' ';
    p = probeNumber(p, FrmGetActiveForm() == under);
    *p++ = ' ';
    probeNumber(p, InsPtEnabled());
    probe("called", name, probeResult);
}

static void draw(void *t, Int16 row, Int16 column, RectangleType *r)
{
    tell("draw", row);
    WinDrawLine(r->topLeft.x, r->topLeft.y + 2, r->topLeft.x + 10 + row * 9, r->topLeft.y + 8);
}

static Err load(void *t, Int16 row, Int16 column, Boolean editable, MemHandle *h, Int16 *offset, Int16 *size, FieldType *field)
{
    tell("load", row);
    *h = text;
    *offset = 0;
    *size = MemHandleSize(text);
    return 0;
}

static Boolean handler(EventType *e)
{
    if (e->eType == tblSelectEvent || e->eType == tblEnterEvent)
        tell(e->eType == tblSelectEvent ? "select" : "enter", e->data.tblSelect.row);
    if (e->eType == frmOpenEvent || e->eType == frmUpdateEvent)
        tell("open", -1);
    return false;
}

static void ask(const Char *name, Boolean loaded, Boolean handled, Boolean focus, const Char *const *taps)
{
    FormType *form = FrmInitForm(2000);
    TableType *table = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 2001));
    UInt16 i, answer;

    for (i = 0; i < 4; i++) {
        TblSetItemStyle(table, i, 0, labelTableItem);
        TblSetItemPtr(table, i, 0, "Row");
        TblSetItemStyle(table, i, 1, loaded ? textTableItem : customTableItem);
        TblSetRowUsable(table, i, i != 2);
    }
    TblSetColumnUsable(table, 0, true);
    TblSetColumnUsable(table, 1, true);
    if (loaded)
        TblSetLoadDataProcedure(table, 1, load);
    else
        TblSetCustomDrawProcedure(table, 1, draw);
    if (handled)
        FrmSetEventHandler(form, handler);
    if (focus)
        FrmSetFocus(under, FrmGetObjectIndex(under, 1902));
    probe("picture", name, "900");
    for (i = 0; taps[i]; i++)
        probe("pen", taps[i], "100");
    answer = FrmDoDialog(form);
    probeNumber(probeResult, answer);
    probe("answered", name, probeResult);
    InsPtEnable(false);
    picture(name);
    FrmDeleteForm(form);
    FrmSetFocus(under, noFocus);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const Char *const ok[] = { "tap 24 149 after 1500", 0 };
    static const Char *const row[] = { "tap 90 83 after 1500", "tap 70 149 after 2200", 0 };

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    text = MemHandleNew(6);
    StrCopy(MemHandleLock(text), "quay ");
    MemHandleUnlock(text);
    under = FrmInitForm(1900);
    FrmSetActiveForm(under);
    FrmDrawForm(under);
    ask("drawn", false, false, false, ok);
    ask("drawn handled", false, true, false, ok);
    ask("drawn tapped", false, true, true, row);
    ask("loaded", true, false, false, ok);
    ask("loaded handled", true, true, true, ok);
    ask("loaded tapped", true, true, false, row);
    probeEnd();
    return 0;
}
