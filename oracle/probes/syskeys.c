/*
 * The system's own keys: a stroke from the writing area up the display,
 * which makes vchrRonamatic, by how far it goes and how; one that stays in
 * a lower corner, the keyboard's keys; what SysHandleEvent makes of the
 * keys: ronamatic, the preference's key queued; the keyboard's and
 * Graffiti Help's, each pictured; the backlight's; an application's by its
 * creator; a library's; and those that switch programs, with the events
 * after.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

static const Char *const strokes[] = {
    "60,200 70,40",
    "60,200 60,130",
    "60,200 60,112",
    "60,200 60,100",
    "40,200 120,60",
    "110,200 100,20",
    "38,212 40,30",
    "60,172 60,60",
    "60,162 60,60",
    "30,210 42,210",
    "30,216 40,209",
    "118,210 130,214",
    "60,200 60,30 60,200",
    "90,190 90,20 40,60",
};

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

/* The keys that come in a while, the pen's events the system's. */
static void events(const Char *what, UInt32 ticks, Boolean give)
{
    EventType event;
    UInt32 until = TimGetTicks() + ticks;
    static Char keys[200];
    Char *p = keys;

    while (TimGetTicks() < until) {
        EvtGetEvent(&event, 5);
        if (event.eType == appStopEvent && p < keys + 180) {
            StrCopy(p, "stop ");
            p += 5;
            continue;
        }
        if (event.eType != keyDownEvent) {
            SysHandleEvent(&event);
            continue;
        }
        if (p < keys + 180) {
            p = probeNumber(p, event.data.keyDown.chr);
            *p++ = '+';
            p = probeNumber(p, event.data.keyDown.modifiers);
            *p++ = ' ';
        }
        if (give)
            SysHandleEvent(&event);
    }
    *p = 0;
    probe("events", what, keys);
}

static void give(const Char *what, UInt16 chr, UInt16 code, UInt16 modifiers)
{
    EventType event;

    MemSet(&event, sizeof event, 0);
    event.eType = keyDownEvent;
    event.data.keyDown.chr = chr;
    event.data.keyDown.keyCode = code;
    event.data.keyDown.modifiers = modifiers;
    number("SysHandleEvent", what, SysHandleEvent(&event));
    events(what, 40, false);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 i;
    Char args[80];
    FormType *form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    FrmSetFocus(form, FrmGetObjectIndex(form, 1001));
    InsPtEnable(false);
    WinDrawLine(0, 40, 159, 80);
    for (i = 0; i < sizeof strokes / sizeof strokes[0]; i++) {
        StrCopy(args, "stroke ");
        StrCat(args, strokes[i]);
        StrCat(args, " after 200");
        probe("pen", args, "1000");
        events(strokes[i], 170, false);
    }
    /* A shortcut begun, and the punctuation shift, before one. */
    probe("pen", "stroke 35,190 65,190 50,172 50,208 after 200", "1000");
    probe("pen", "stroke 60,200 60,30 after 1600", "1000");
    probe("pen", "stroke 35,172 65,172 65,208 after 3000", "1000");
    events("shortcut first", 450, false);
    probe("pen", "tap 60 185 after 200", "100");
    probe("pen", "stroke 60,200 60,30 after 700", "1000");
    events("punctuation first", 250, false);

    give("ronamatic", 0x10E, 0, 8);
    PrefSetPreference(prefRonamaticChar, 0x0113);
    give("ronamatic, backlight", 0x10E, 0, 8);
    PrefSetPreference(prefRonamaticChar, 0x010F);
    give("ronamatic, no command", 0x10E, 0, 0);
    give("backlight", 0x113, 0, 8);
    pictureLater("keyboard", 800);
    probe("pen", "tap 22 150 after 1200", "200");
    give("keyboard", 0x109, 0, 8);
    InsPtEnable(false);
    pictureLater("help", 800);
    probe("pen", "tap 22 150 after 1200", "200");
    give("help", 0x10F, 0, 8);
    InsPtEnable(false);
    probe("pen", "stroke 60,200 60,30 after 200", "1000");
    pictureLater("drawn", 2000);
    probe("pen", "tap 22 150 after 2500", "200");
    events("drawn", 400, true);
    give("memo", 0x6D65, 0x6D6F, 0x0200);
    give("no such", 0x7A7A, 0x7A7A, 0x0200);
    give("library", 0x115, 2, 0x0400);
    give("library again", 0x115, 2, 0x0400);
    give("sync", 0x209, 0, 8);
    give("modem sync", 0x20A, 0, 8);
    give("lock", 0x112, 0, 8);
    InsPtEnable(false);
    picture("after");
    probeEnd();
    return 0;
}
