/*
 * A match tapped in Find's results: the probe calls Find with a block for
 * the match, filled with 0xEE; the host types "memo" and taps OK. The
 * probe searches itself, as in findcalls, and saves a match of its record
 * 3; the other programs search after it; the results pictured. The host
 * taps the probe's match: the probe, which called Find, is launched with
 * sysAppLaunchCmdGoTo and records its flags and the block it is given;
 * after Find returns, the block Find was given; the screen pictured; and
 * the events then waiting, each one's type, and a key's character and
 * modifiers. Screens by hash only.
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

static FindParamsPtr given;

static void found(const Char *in)
{
    UInt16 pos = 0xFFFF;
    Boolean yes = FindStrInStr(in, given->strToFind, &pos);
    Char *p = probeNumber(probeResult, yes);

    field(p, pos);
    probeHex(probeArgs, (const UInt8 *)in, StrLen(in));
    probe("found", probeArgs, probeResult);
}

static void search(FindParamsPtr f)
{
    RectangleType r;
    Char *p;
    Boolean full;

    params("given", f);
    given = f;
    found("memo pad");
    found("Memo Pad");
    found("the memo pad");
    found("rememo");
    found("re-memo");
    found("re.memo");
    found("memos");
    found("mem");
    found("MEMO");
    found("a memo memo");
    found("me mo");
    found("memo");
    found("x memo");
    found("x(memo");
    found("x'memo");
    found("");
    found("1memo");
    found("_memo");
    found("\351memo");
    found("\240memo");
    found("x\tmemo");
    found("x:memo");
    found("me");
    found("xmemo memo");
    number("width", "Probe", FntCharsWidth("Probe", 5));
    number("width", "Addresses", FntCharsWidth("Addresses", 9));
    number("width", "Memos", FntCharsWidth("Memos", 5));
    number("width", "To Do Items", FntCharsWidth("To Do Items", 11));
    number("width", "Mail Messages", FntCharsWidth("Mail Messages", 13));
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
    probe("key", "type memo after 2000", "0");
    pictureLater("typed", 3800);
    ask(25, 146, 4000);
    pictureLater("results", 7000);
    ask(30, 49, 7500);
    {
        GoToParamsType g;
        Char *p;

        MemSet(&g, sizeof(g), 0xEE);
        Find(&g);
        p = probeNumber(probeResult, g.searchStrLen);
        p = field(p, g.dbCardNo);
        p = field(p, (Int32)g.dbID);
        p = field(p, g.recordNum);
        p = field(p, g.matchPos);
        p = field(p, g.matchFieldNum);
        field(p, (Int32)g.matchCustom);
        probe("goto", "after", probeResult);
    }
    picture("after");
    {
        EventType e;
        UInt16 i;

        for (i = 0; i < 20; i++) {
            EvtGetEvent(&e, 10);
            if (e.eType == nilEvent)
                continue;
            number("event", "type", e.eType);
            if (e.eType == keyDownEvent) {
                number("event", "key", e.data.keyDown.chr);
                number("event", "modifiers", e.data.keyDown.modifiers);
            }
        }
    }
    probeEnd();
    return 0;
}
