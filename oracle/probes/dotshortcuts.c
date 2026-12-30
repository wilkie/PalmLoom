/*
 * Shortcuts that do more than type: the ROM's .3 to .7, their expansions
 * given to names of letters easily drawn: the user's name shown, with
 * none, as DlkGetSyncInfo leaves it and with one, and forgotten; the ROM's date;
 * the battery's kind, turned twice; no Auto-Off. Then a shortcut whose
 * name, dt, begins another's, dts; the shortcut stroke after a letter,
 * and the command stroke after one. The strokes drawn by the host, with
 * no field to take them, and the events that come of them, by what makes
 * them.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"
#include <DLServer.h>

extern UInt16 batteryInfo(Boolean set, UInt16 *warn, UInt16 *critical, Int16 *ticks, UInt8 *kind,
                          Boolean *plugged, UInt8 *percent)
    SYS_TRAP(0xA324);

#define SHORTCUT "35,190 65,190 50,172 50,208"
#define COMMAND "36,208 64,172"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void stroke(const Char *points, Int32 after)
{
    Char args[120];

    StrCopy(args, "stroke ");
    StrCat(args, points);
    StrCat(args, " after ");
    probeNumber(args + StrLen(args), after);
    probe("pen", args, "1000");
}

static const Char *letter(Char c)
{
    switch (c) {
    case 't':
        return "35,172 65,172 65,208";
    case 's':
        return "64,174 40,175 38,186 62,194 60,206 36,207";
    case 'd':
        return "38,172 38,208 38,172 60,182 60,198 38,208";
    case '/':
        return COMMAND;
    default:
        return SHORTCUT;
    }
}

/* What is drawn, a stroke each, and the characters that come of it. */
static void draw(const Char *what, const Char *seen)
{
    EventType event;
    UInt32 until;
    Int32 at = 300;
    const Char *c;
    Char *p = probeResult;
    static Char keys[200];

    for (c = what; *c; c++) {
        stroke(letter(*c), at);
        at += 1400;
    }
    if (seen)
        pictureLater(seen, at + 300);
    /* The user's name stays up two seconds. */
    until = TimGetTicks() + (at + (seen ? 3500 : 600)) / 10;
    p = keys;
    while (TimGetTicks() < until) {
        EvtGetEvent(&event, 5);
        SysHandleEvent(&event);
        if (event.eType != keyDownEvent || p > keys + 180)
            continue;
        p = probeNumber(p, event.data.keyDown.chr);
        if (event.data.keyDown.modifiers) {
            *p++ = '+';
            p = probeNumber(p, event.data.keyDown.modifiers);
        }
        *p++ = ' ';
    }
    *p = 0;
    probe("keys", what, keys);
}

static void kind(const Char *args)
{
    UInt8 k = 9;

    batteryInfo(false, 0, 0, 0, &k, 0, 0);
    number("SysBatteryInfo's kind", args, k);
    number("PrefGetPreference 15", args, PrefGetPreference(15));
}

static void user(const Char *args)
{
    DmOpenRef db = PrefOpenPreferenceDB(false);

    number("psys 4", args, DmFindResource(db, 'psys', 4, 0) != (UInt16)-1);
    number("resources", args, DmNumResources(db));
    DmCloseDatabase(db);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    WinDrawLine(0, 40, 159, 80);
    GrfAddMacro("td", (UInt8 *)"\003\002", 2);
    GrfAddMacro("tt", (UInt8 *)"\003\003", 2);
    GrfAddMacro("st", (UInt8 *)"\003\004", 2);
    GrfAddMacro("dd", (UInt8 *)"a\003\005b", 4);
    GrfAddMacro("sd", (UInt8 *)"\003\006", 2);
    GrfAddMacro("dt", (UInt8 *)"whole", 5);

    user("at first");
    draw("*tt", "no name");
    picture("after");
    DlkGetSyncInfo(0, 0, 0, 0, 0, 0);
    user("asked");
    draw("*tt", "user");
    {
        UInt8 prefs[52];

        MemSet(prefs, sizeof prefs, 0);
        prefs[2] = 0x01;
        prefs[3] = 0xE2;
        prefs[36] = 8;
        StrCopy((Char *)prefs + 40, "Someone");
        PrefSetAppPreferences('psys', 4, 0x0102, prefs, sizeof prefs, false);
    }
    draw("*tt", "Someone");
    draw("*st", 0);
    user("forgotten");
    draw("*dd", 0);
    kind("at first");
    draw("*sd", 0);
    kind("turned");
    draw("*sd", 0);
    kind("back");
    draw("*td", 0);
    number("SysSetAutoOffTime", "", SysSetAutoOffTime(120));
    draw("*dt", 0);
    draw("*d*dt", 0);
    draw("*d/", 0);
    probeEnd();
    return 0;
}
