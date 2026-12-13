/*
 * The word Find keeps: Saved Preferences' resources listed, each one's
 * type, ID and size, small ones' bytes, and psys 2's word to its end;
 * and the database's modification number. Then the probe calls Find
 * three times: "memo" typed, OK, the probe's search noting what it is
 * given, Cancel, listed; "ab", OK, Cancel, listed; "xyz" typed and the
 * dialog cancelled, listed. The probe has no form, and its dialog is not
 * given the word kept.
 */

#include "probe.h"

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
    params("given", f);
    probe("typed", "given", f->strAsTyped);
}

static void listing(const Char *when)
{
    DmOpenRef db = PrefOpenPreferenceDB(true);
    UInt16 i, n;
    Char args[48];

    if (!db) {
        probe("prefs", when, "none");
        return;
    }
    n = DmNumResources(db);
    number("resources", when, n);
    for (i = 0; i < n; i++) {
        DmResType type;
        DmResID id;
        MemHandle h;
        Char *p;
        UInt32 size;

        DmResourceInfo(db, i, &type, &id, 0);
        h = DmGetResourceIndex(db, i);
        size = h ? MemHandleSize(h) : 0;
        StrCopy(args, when);
        StrCat(args, " ");
        p = args + StrLen(args);
        probeNumber(p, i);
        p = probeHex(probeResult, (const UInt8 *)&type, 4);
        p = field(p, id);
        p = field(p, (Int32)size);
        if (type == 'psys' && id == 2 && h) {
            Char *word = (Char *)MemHandleLock(h);

            *p++ = ' ';
            probeHex(p, (const UInt8 *)word, StrLen(word) + 1);
            MemHandleUnlock(h);
        } else if (size <= 24 && h) {
            *p++ = ' ';
            probeHex(p, (const UInt8 *)MemHandleLock(h), (UInt16)size);
            MemHandleUnlock(h);
        }
        probe("resource", args, probeResult);
    }
    DmCloseDatabase(db);
    {
        UInt32 mod = 0;

        DmDatabaseInfo(0, DmFindDatabase(0, "Saved Preferences"), 0, 0, 0, 0, 0, 0, &mod, 0, 0, 0, 0);
        number("changes", when, (Int32)mod);
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd == sysAppLaunchCmdFind) {
        search((FindParamsPtr)cmdPBP);
        return 0;
    }
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    listing("before");
    probe("key", "type memo after 2000", "0");
    ask(25, 146, 4000);
    ask(25, 147, 7500);
    Find(0);
    listing("first");
    probe("key", "type ab after 2000", "0");
    ask(25, 146, 4000);
    ask(25, 147, 7500);
    Find(0);
    listing("second");
    probe("key", "type xyz after 2000", "0");
    ask(68, 146, 4000);
    Find(0);
    listing("cancelled");
    probeEnd();
    return 0;
}
