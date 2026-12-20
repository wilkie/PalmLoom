/*
 * A match tapped in Find's results, Find opened by the silkscreen's
 * button, not called: the probe runs its own event loop, each event given
 * to SysHandleEvent. The host taps Find, types "memo" and taps OK; the
 * probe, the program running, searches itself as in findgoto, saving a
 * match of its record 3; the results pictured. The host taps the probe's
 * match: how the probe hears of it, a launch with sysAppLaunchCmdGoTo,
 * its flags and the block it is given, or an event, each one's type but
 * the pen's, and a key's character and modifiers; the screen pictured.
 * Screens by hash only.
 */

#define ALLOW_ACCESS_TO_INTERNALS_OF_WINDOWS
#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void ask(Int16 x, Int16 y, Int32 after)
{
    Char args[40];
    Char *p;

    StrCopy(args, "tap ");
    p = probeNumber(args + 4, x);
    *p++ = ' ';
    p = probeNumber(p, y);
    if (after) {
        StrCopy(p, " after ");
        probeNumber(p + 7, after);
    }
    probeNumber(probeResult, 200);
    probe("pen", args, probeResult);
}

static Char *field(Char *p, Int32 value)
{
    *p++ = ' ';
    return probeNumber(p, value);
}

static void params(const Char *step, FindParamsPtr f)
{
    Char *p = probeNumber(probeResult, f->dbAccesMode);

    p = field(p, f->recordNum);
    p = field(p, f->more);
    p = field(p, f->numMatches);
    p = field(p, f->lineNumber);
    p = field(p, f->continuation);
    p = field(p, f->searchedCaller);
    p = field(p, f->newSearch);
    probe("params", step, probeResult);
    probe("typed", step, f->strAsTyped);
    probeHex(probeResult, (const UInt8 *)f->strToFind, StrLen(f->strToFind));
    probe("to find", step, probeResult);
}

static void search(FindParamsPtr f)
{
    RectangleType r;
    Char *p;
    Boolean full;

    params("given", f);
    full = FindDrawHeader(f, "Probe");
    number("header", "Probe", full);
    params("header", f);
    full = FindSaveMatch(f, 3, 5, 2, 0x1234, 0, 0);
    number("saved", "3 5 2", full);
    params("saved", f);
    p = probeNumber(probeResult, f->match[0].appCardNo);
    p = field(p, f->match[0].foundInCaller);
    p = field(p, f->match[0].dbCardNo);
    p = field(p, f->match[0].dbID == 0);
    p = field(p, f->match[0].recordNum);
    p = field(p, f->match[0].matchPos);
    p = field(p, f->match[0].matchFieldNum);
    field(p, f->match[0].matchCustom);
    probe("match", "0", probeResult);
    FindGetLineBounds(f, &r);
    p = probeNumber(probeResult, r.topLeft.x);
    p = field(p, r.topLeft.y);
    p = field(p, r.extent.x);
    field(p, r.extent.y);
    probe("bounds", "line", probeResult);
    WinDrawChars("probe line", 10, r.topLeft.x, r.topLeft.y);
    f->lineNumber++;
    params("drawn", f);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    EventType e;
    UInt16 i, n = 0;

    if (cmd == sysAppLaunchCmdFind) {
        number("launched", "find", launchFlags);
        search((FindParamsPtr)cmdPBP);
        return 0;
    }
    if (cmd == sysAppLaunchCmdGoTo) {
        GoToParamsPtr g = (GoToParamsPtr)cmdPBP;
        Char *p;

        number("launched", "goto", launchFlags);
        p = probeNumber(probeResult, g->searchStrLen);
        p = field(p, g->dbCardNo);
        p = field(p, g->dbID == 0);
        p = field(p, g->recordNum);
        p = field(p, g->matchPos);
        p = field(p, g->matchFieldNum);
        field(p, g->matchCustom);
        probe("goto", "given", probeResult);
        return 0;
    }
    if (cmd != sysAppLaunchCmdNormalLaunch) {
        number("launched", "other", cmd);
        number("flags", "other", launchFlags);
        return 0;
    }
    if (!probeOpen())
        return 0;
    pictureOpen();
    ask(146, 206, 1500);
    probe("key", "type memo after 2500", "0");
    ask(25, 146, 4000);
    pictureLater("results", 7000);
    ask(30, 49, 7500);
    pictureLater("tapped", 8500);
    for (i = 0; i < 1200; i++) {
        EvtGetEvent(&e, 1);
        if (e.eType != nilEvent && e.eType != penDownEvent && e.eType != penMoveEvent && e.eType != penUpEvent && n < 30) {
            number("event", "type", e.eType);
            if (e.eType == keyDownEvent) {
                number("event", "chr", e.data.keyDown.chr);
                number("event", "modifiers", e.data.keyDown.modifiers);
            }
            n++;
        }
        if (e.eType == appStopEvent)
            break;
        SysHandleEvent(&e);
    }
    number("loop", "ended", i);
    picture("after");
    probeEnd();
    return 0;
}
