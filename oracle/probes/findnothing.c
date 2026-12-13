/*
 * Find with nothing found: the probe calls Find; the host types "zqzq",
 * which nothing holds, and taps OK. The probe, the program that called
 * it, records its launches, the parameters it is given, and draws its
 * heading with FindDrawHeader, saving no match; the other programs search
 * after it. The results pictured: "No matches for", each heading, Cancel;
 * Cancel, and the screen after. Screens by hash only.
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
    Boolean full;

    params("given", f);
    full = FindDrawHeader(f, "Probe");
    number("header", "Probe", full);
    params("header", f);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd == sysAppLaunchCmdFind) {
        number("launched", "find", launchFlags);
        search((FindParamsPtr)cmdPBP);
        return 0;
    }
    if (cmd != sysAppLaunchCmdNormalLaunch) {
        number("launched", "other", cmd);
        return 0;
    }
    if (!probeOpen())
        return 0;
    pictureOpen();
    probe("key", "type zqzq after 2000", "0");
    ask(25, 146, 4000);
    pictureLater("results", 7000);
    ask(25, 147, 7500);
    pictureLater("after cancel", 8500);
    Find(0);
    picture("after");
    probeEnd();
    return 0;
}
