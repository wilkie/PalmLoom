/*
 * Find's headings on a page's last line and on a page continued: the
 * probe calls Find; the host types "memo" and taps OK. The probe draws
 * its heading and saves matches of records 100 and on, each on its line;
 * on the last line it draws a second heading, "Last", and saves again,
 * which fills the page: each answer and the parameters after. The
 * results pictured; Find More: the probe, continuing, draws its heading
 * again and saves until the page is full; pictured; Cancel, and the
 * screen after. Screens by hash only.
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
    Boolean full;
    UInt16 i;
    Char name[8];

    params("given", f);
    full = FindDrawHeader(f, "Probe");
    number("header", "Probe", full);
    params("header", f);
    if (full)
        return;
    for (i = 0; i < 12; i++) {
        if (!f->continuation && f->lineNumber == 8) {
            full = FindDrawHeader(f, "Last");
            number("header", "Last", full);
            params("last", f);
            if (full)
                return;
        }
        full = FindSaveMatch(f, 100 + i, i, 0, 0, 0, 0);
        number("saved", "", full);
        params("saved", f);
        if (full)
            return;
        FindGetLineBounds(f, &r);
        StrCopy(name, "line ");
        probeNumber(name + 5, 100 + i);
        WinDrawChars(name, StrLen(name), r.topLeft.x, r.topLeft.y);
        f->lineNumber++;
    }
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
    probe("key", "type memo after 2000", "0");
    ask(25, 146, 4000);
    pictureLater("full", 7000);
    ask(70, 147, 7500);
    pictureLater("more", 10500);
    ask(25, 147, 11000);
    pictureLater("after cancel", 12000);
    Find(0);
    picture("after");
    probeEnd();
    return 0;
}
