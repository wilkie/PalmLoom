/*
 * What no other recording reached, by the coverage of a full replay: the
 * length SndPlaySmf gives of tunes by 24, 25, 29 and 30 frames a second,
 * with a tempo said, a system message, a program change and a running
 * status; a file opened twice, for reading and for writing; FrmActiveState
 * kept and put back with no form active and with one, and of a state never
 * kept; TblHandleEvent of a fldEnterEvent and of a table not editable,
 * FldHandleEvent of a fldHeightChangedEvent with the focus and without,
 * FldGetTextHeight of a field with no text; a repeating button the pen
 * slides off and back on; and FrmDoDialog of a form with a check box, a
 * popup trigger, push buttons and a selector trigger, each tapped. The
 * forms are in unrun.rcp.
 */

#define PICTURE_LATER
#include "alerts.h"
#include "picture.h"

extern Err playSmf(void *channel, UInt8 command, UInt8 *tune, void *options, void *range, void *callbacks, Boolean wait)
    SYS_TRAP(sysTrapSndPlaySmf);
extern Err activeState(void *state, Boolean save)
    SYS_TRAP(0xA33B);

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

/* A tune of one track: its division, and its events. */
static void tune(const Char *name, UInt16 division, const UInt8 *events, UInt16 length)
{
    static UInt8 smf[120];
    static const UInt8 head[] = { 'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, 0, 0, 'M', 'T', 'r', 'k', 0, 0, 0 };
    UInt32 options[6];

    MemMove(smf, head, sizeof head);
    smf[12] = (UInt8)(division >> 8);
    smf[13] = (UInt8)division;
    smf[21] = (UInt8)length;
    MemMove(smf + 22, events, length);
    MemSet(options, sizeof options, 0);
    options[1] = 55;
    ALERTS("SndPlaySmf", name, playSmf(0, 2, smf, options, 0, 0, false));
    number("the duration", name, options[1]);
}

static void tunes(void)
{
    static const UInt8 plain[] = { 0, 0x90, 60, 64, 96, 0x80, 60, 0, 0, 0xFF, 0x2F, 0 };
    static const UInt8 tempo[] = { 0, 0xFF, 0x51, 3, 0x0F, 0x42, 0x40, 0, 0x90, 60, 64, 96, 0x80, 60, 0, 0, 0xFF, 0x2F, 0 };
    static const UInt8 later[] = { 0, 0x90, 60, 64, 96, 0x80, 60, 0, 0, 0xFF, 0x51, 3, 0x03, 0xD0, 0x90, 96, 0x90, 62, 64, 96,
        0x80, 62, 0, 0, 0xFF, 0x2F, 0 };
    static const UInt8 system[] = { 0, 0xF0, 3, 1, 2, 0xF7, 48, 0xC0, 5, 0, 0x90, 60, 64, 96, 60, 0, 24, 0xF7, 1, 9, 0, 0xFF, 0x2F, 0 };
    static const UInt8 text[] = { 10, 0xFF, 1, 2, 'a', 'b', 0, 0x90, 60, 64, 96, 0xE0, 1, 2, 30, 0xD0, 7, 0, 0x80, 60, 0, 0, 0xFF, 0x2F, 0 };
    static const UInt8 sysex[] = { 0, 0xF0, 3, 1, 2, 0xF7, 48, 0xC0, 5, 0, 0x90, 60, 64, 96, 0x80, 60, 0, 0, 0xFF, 0x2F, 0 };
    static const UInt8 nothing[] = { 5, 60, 64, 96, 0x80, 60, 0, 0, 0xFF, 0x2F, 0 };
    static const UInt8 since[] = { 0, 0x90, 60, 64, 96, 0xFF, 1, 1, 'a', 0, 60, 0, 0, 0xFF, 0x2F, 0 };
    static const UInt8 running[] = { 0, 0x90, 60, 64, 96, 60, 0, 48, 62, 64, 48, 62, 0, 0, 0xFF, 0x2F, 0 };
    static const UInt8 brief[] = { 0, 0xFF, 0x51, 2, 1, 2, 96, 0x90, 60, 64, 0, 0xFF, 0x2F, 0 };
    static const UInt8 small[] = { 1, 0x90, 60, 64, 1, 60, 0, 1, 62, 64, 30, 62, 0, 1, 0xFF, 0x2F, 0 };
    static const UInt8 large[] = { 0, 0x90, 60, 64, 0x87, 0x68, 60, 0, 0, 0xFF, 0x2F, 0 };

    tune("plain", 96, plain, sizeof plain);
    tune("30 frames", 0xE228, plain, sizeof plain);
    tune("29 frames", 0xE328, plain, sizeof plain);
    tune("25 frames", 0xE728, plain, sizeof plain);
    tune("24 frames", 0xE828, plain, sizeof plain);
    tune("23 frames", 0xE928, plain, sizeof plain);
    tune("24 frames of 1", 0xE801, plain, sizeof plain);
    tune("tempo", 96, tempo, sizeof tempo);
    tune("tempo by frames", 0xE728, tempo, sizeof tempo);
    tune("tempo later", 96, later, sizeof later);
    tune("system", 96, system, sizeof system);
    tune("text", 96, text, sizeof text);
    tune("system alone", 96, system, 6);
    tune("0xF0 only", 96, sysex, sizeof sysex);
    tune("no end", 96, plain, 8);
    tune("end cut", 96, plain, 10);
    tune("no status", 96, nothing, sizeof nothing);
    tune("no status since a text", 96, since, sizeof since);
    tune("running", 96, running, sizeof running);
    tune("short tempo", 96, brief, sizeof brief);
    tune("small steps", 960, small, sizeof small);
    tune("a long step", 7, large, sizeof large);
    tune("nothing but an end", 96, plain + 8, 4);
}

static void opened(const Char *name, UInt32 mode)
{
    Err error = 99;
    FileHand file;

    file = FileOpen(0, "Unrun", 'DATA', 'PLpr', mode, &error);
    number("FileOpen", name, file != 0);
    number("its error", name, error);
    if (file)
        number("FileClose", name, FileClose(file));
}

static void files(void)
{
    Err error = 99;
    FileHand first;

    first = FileOpen(0, "Unrun", 'DATA', 'PLpr', fileModeReadWrite, &error);
    number("FileOpen", "first", first != 0);
    number("its error", "first", error);
    number("FileWrite", "first", FileWrite(first, "abcdef", 1, 6, &error));
    opened("to read, one writing", fileModeReadOnly);
    opened("to write, one writing", fileModeUpdate);
    opened("to write again, one writing", fileModeReadWrite);
    number("FileClose", "first", FileClose(first));
    first = FileOpen(0, "Unrun", 'DATA', 'PLpr', fileModeReadOnly, &error);
    number("FileOpen", "reading", first != 0);
    opened("to read, one reading", fileModeReadOnly);
    opened("to write, one reading", fileModeUpdate);
    opened("to append, one reading", fileModeAppend);
    number("FileClose", "reading", FileClose(first));
    number("FileDelete", "", FileDelete(0, "Unrun"));
}

static void windows(const Char *name, WindowType *was)
{
    number("the draw window is the one before", name, WinGetDrawWindow() == was);
    number("the active window", name, WinGetActiveWindow() != 0);
    number("the active form", name, FrmGetActiveForm() != 0);
    number("InsPtEnabled", name, InsPtEnabled());
}

static void states(FormType *form)
{
    UInt8 state[40];
    Int16 x = -9, y = -9;
    WindowType *display = (WindowType *)WinGetDisplayWindow();

    FrmSetFocus(form, FrmGetObjectIndex(form, 1100));
    InsPtGetLocation(&x, &y);
    ALERTS("FrmActiveState", "kept", activeState(state, true));
    number("its first byte", "kept", state[0]);
    number("its second", "kept", state[1]);
    InsPtEnable(false);
    InsPtSetLocation(3, 4);
    ALERTS("FrmActiveState", "put back", activeState(state, false));
    windows("put back", display);
    number("across", "put back", -1);
    {
        Int16 left = -9, top = -9;

        InsPtGetLocation(&left, &top);
        number("as it was", "put back", left == x && top == y);
    }
    FrmSetFocus(form, noFocus);
    FrmSetActiveForm(0);
    WinSetDrawWindow(display);
    windows("none active", display);
    MemSet(state, sizeof state, 0xEE);
    ALERTS("FrmActiveState", "none active, kept", activeState(state, true));
    probeHex(probeResult, state, 2);
    probe("the state", "none active", probeResult);
    number("its draw window", "none active", *(WindowType **)(state + 10) == display);
    number("its active window", "none active", *(WindowType **)(state + 14) != 0);
    FrmSetActiveForm(form);
    windows("active again", display);
    ALERTS("FrmActiveState", "none active, put back", activeState(state, false));
    windows("none active, put back", display);
    FrmSetActiveForm(form);
    WinSetDrawWindow(FrmGetWindowHandle(form));
}

static void events(FormType *form)
{
    TableType *table = (TableType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1101));
    FieldType *field = (FieldType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1100));
    EventType e;
    Int16 i;

    number("FldGetTextHeight", "no text", FldGetTextHeight(field));
    MemSet(&e, sizeof e, 0);
    e.eType = fldHeightChangedEvent;
    e.data.fldHeightChanged.fieldID = 1100;
    e.data.fldHeightChanged.pField = field;
    e.data.fldHeightChanged.newHeight = 24;
    FldHandleEvent(field, &e);
    number("InsPtEnabled", "height changed, no focus", InsPtEnabled());
    FrmSetFocus(form, FrmGetObjectIndex(form, 1100));
    InsPtEnable(false);
    FldHandleEvent(field, &e);
    number("InsPtEnabled", "height changed, focus", InsPtEnabled());
    picture("height changed");
    FrmSetFocus(form, noFocus);
    for (i = 0; i < 3; i++) {
        TblSetItemStyle(table, i, 0, labelTableItem);
        TblSetItemPtr(table, i, 0, i ? "two" : "one");
    }
    TblSetColumnUsable(table, 0, true);
    TblDrawTable(table);
    e.eType = fldEnterEvent;
    e.data.fldEnter.fieldID = 1100;
    e.data.fldEnter.pField = field;
    ALERTS("TblHandleEvent", "a field's enter", TblHandleEvent(table, &e));
    picture("a field's enter");
    TblSelectItem(table, 1, 0);
    picture("selected");
    probe("pen", "stroke 20,100 20,118 100,118 after 100", "900");
    for (i = 0; i < 40; i++) {
        EvtGetEvent(&e, 5);
        if (e.eType == nilEvent)
            continue;
        number("event", "off the selected", e.eType);
        number("TblHandleEvent", "off the selected", TblHandleEvent(table, &e));
    }
    picture("off the selected");
}

static void repeated(FormType *form)
{
    UInt32 until = TimGetTicks() + 330;
    EventType e;
    Int16 repeats = 0;

    probe("pen", "stroke 130,26 130,26 130,60 130,60 130,26 130,26 after 200", "2000");
    while (TimGetTicks() < until) {
        EvtGetEvent(&e, 5);
        if (e.eType == ctlRepeatEvent)
            repeats++;
        else if (e.eType == ctlEnterEvent || e.eType == ctlExitEvent || e.eType == ctlSelectEvent)
            number("event", "repeating, off and on", e.eType);
        FrmHandleEvent(form, &e);
    }
    number("repeats", "off and on", repeats);
    picture("repeating, off and on");
}

static void dialog(void)
{
    FormType *form = FrmInitForm(1300);
    UInt16 button;

    probe("pen", "tap 20 84 after 600", "200");
    pictureLater("check box", 1200);
    probe("pen", "tap 20 84 after 1500", "200");
    pictureLater("check box again", 2100);
    probe("pen", "tap 100 84 after 2400", "200");
    pictureLater("the list", 3000);
    probe("pen", "tap 100 96 after 3300", "200");
    pictureLater("the list gone", 3900);
    probe("pen", "tap 50 104 after 4200", "200");
    pictureLater("push button", 4800);
    probe("pen", "tap 120 104 after 5100", "200");
    pictureLater("selector", 5700);
    probe("pen", "tap 28 146 after 6000", "200");
    button = FrmDoDialog(form);
    number("FrmDoDialog", "", button);
    number("the check box", "", CtlGetValue((ControlType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1301))));
    number("the group", "", FrmGetObjectId(form, FrmGetControlGroupSelection(form, 1)));
    probe("the trigger", "", CtlGetLabel((ControlType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1302))));
    number("the list", "", LstGetSelection((ListType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1303))));
    FrmDeleteForm(form);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    alertsOpen();
    pictureOpen();
    tunes();
    files();
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    states(form);
    events(form);
    repeated(form);
    dialog();
    alertsClose();
    probeEnd();
    return 0;
}
