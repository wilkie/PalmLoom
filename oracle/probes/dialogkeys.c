/*
 * Keys typed while a dialog of the system's waits inside a call, the
 * host's EvtEnqueueKey, as the system next calls EvtGetEvent: "c" in an
 * alert, the Tips, the Graffiti help, Set Date and the keyboard, a tap on
 * none of its objects, "ab", and the tap that ends it; in a popup list,
 * "c" and a tap beside it. Pictured after each: what the call answers,
 * the picture after, the keys left queued, and how long it took.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void later(const Char *name, const Char *what, UInt32 after)
{
    Char label[32];

    StrCopy(label, name);
    StrCat(label, " ");
    StrCat(label, what);
    pictureLater(label, after);
}

static UInt32 began;

static void ask(const Char *name, const Char *blank, const Char *tap)
{
    probe("key", "type c after 1500", "0");
    later(name, "c", 2700);
    if (blank) {
        probe("pen", blank, "200");
        later(name, "tapped", 4000);
        probe("key", "type ab after 4200", "0");
        later(name, "ab", 5400);
    }
    probe("pen", tap, "200");
    began = TimGetTicks();
}

static void left(const Char *name)
{
    UInt32 took = TimGetTicks() - began, end = TimGetTicks() + 60;
    EventType event;

    picture(name);
    number("half seconds", name, (Int32)((took + 25) / 50));
    while (TimGetTicks() < end) {
        EvtGetEvent(&event, 10);
        if (event.eType == keyDownEvent)
            number("key", name, event.data.keyDown.chr);
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    Int16 month = 1, day = 15, year = 1998;
    FormType *form;
    ListType *list;
    FieldType *field;
    Char *text;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    field = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1100));
    list = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1101));

    ask("alert", "tap 100 148 after 3000", "tap 20 147 after 6000");
    number("FrmAlert", "", FrmAlert(1200));
    left("alert");

    ask("tips", "tap 100 150 after 3000", "tap 20 147 after 6000");
    FrmHelp(1712);
    left("tips");

    ask("graffiti", "tap 100 152 after 3000", "tap 25 150 after 6000");
    SysGraffitiReferenceDialog(referenceDefault);
    left("graffiti");

    ask("popup", 0, "tap 150 140 after 6000");
    number("LstPopupList", "", LstPopupList(list));
    left("popup");

    ask("day", "tap 80 4 after 3000", "tap 80 100 after 6000");
    number("SelectDay", "", SelectDay(selectDayByDay, &month, &day, &year, "Set Date"));
    number("day", "", month * 100 + day);
    left("day");

    FrmSetFocus(form, FrmGetObjectIndex(form, 1100));
    ask("keyboard", "tap 110 150 after 3000", "tap 22 150 after 6000");
    SysKeyboardDialog(kbdDefault);
    text = FldGetTextPtr(field);
    probe("FldGetTextPtr", "", text ? text : "none");
    left("keyboard");

    probeEnd();
    return 0;
}
