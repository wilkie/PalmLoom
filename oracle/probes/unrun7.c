/*
 * The dynamic heap full, as programs meet it: chunks, windows, a form, the
 * clipboard, a feature, a database opened, the version's string, an array
 * of pointers and a field that grows, each with no room; and some again
 * once there is.
 */

#include "alerts.h"

static MemHandle filling[200];
static Int16 filled;
static LocalID database;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void fill(void)
{
    UInt32 size;

    for (size = 20000; size >= 2; size = size > 8 ? size / 2 : size - 2)
        while (filled < 200 && (filling[filled] = MemHandleNew(size)) != 0)
            filled++;
}

static void emptied(void)
{
    while (filled)
        MemHandleFree(filling[--filled]);
}

static void tried(const Char *args)
{
    DmOpenRef db;
    UInt16 error = 99;
    RectangleType r = { { 0, 0 }, { 80, 80 } };
    WinHandle w;

    number("MemPtrNew", args, MemPtrNew(100) != 0);
    number("MemHandleNew", args, MemHandleNew(100) != 0);
    number("DmGetLastErr", args, DmGetLastErr());
    db = DmOpenDatabase(0, database, dmModeReadOnly);
    number("DmOpenDatabase", args, db != 0);
    if (!db)
        number("DmGetLastErr", args, DmGetLastErr());
    w = WinCreateOffscreenWindow(80, 80, screenFormat, &error);
    number("WinCreateOffscreenWindow", args, w != 0);
    number("its error", args, error);
    error = 99;
    w = WinSaveBits(&r, &error);
    number("WinSaveBits", args, w != 0);
    number("its error", args, error);
    number("SysGetOSVersionString", args, SysGetOSVersionString() != 0);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static Char many[] = "some words to put in a field, and more of them than there is room for";
    FormType *form;
    FieldType *field;
    RectangleType r = { { 10, 10 }, { 30, 30 } };
    UInt16 error = 0;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    DmCreateDatabase(0, "PLopen", 'PLpr', 'open', false);
    database = DmFindDatabase(0, "PLopen");
    form = FrmInitForm(1700);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    field = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1701));
    number("FldInsert", "before", FldInsert(field, "a", 1));
    fill();
    tried("full");
    emptied();
    tried("with room");
    fill();
    alertsOpen();
    ALERTS("WinCreateWindow", "full", WinCreateWindow(&r, simpleFrame, true, true, &error) != 0);
    ALERTS("SysFormPointerArrayToStrings", "full", SysFormPointerArrayToStrings(many, 1) != 0);
    ALERTS("ClipboardAddItem", "full", (ClipboardAddItem(clipboardText, many, 60), 0));
    ALERTS("FrmInitForm", "full", FrmInitForm(1702) != 0);
    ALERTS("FldInsert", "full", FldInsert(field, many, StrLen(many)));
    ALERTS("FtrSet", "full", FtrSet('PLpr', 1, 7));
    alertsClose();
    probeEnd();
    return 0;
}
