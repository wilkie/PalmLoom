/*
 * DmFindSortPosition with deleted records where sortdeleted.c leaves them
 * out: after a run of records equal to the one sought, and after the
 * record below a deleted middle with records not deleted beyond. Told by
 * a comparator that writes down what it is asked: databases of
 * one-letter records, those marked here deleted with DmDeleteRecord, and
 * the position found for letters before, between and after them.
 */

#include "probe.h"

static Char asked[96];

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static Int16 compare(void *a, void *b, Int16 other, SortRecordInfoPtr ai,
                     SortRecordInfoPtr bi, MemHandle appInfo)
{
    Char *p = asked + StrLen(asked);

    *p++ = *(Char *)b;
    *p++ = ' ';
    *p = 0;
    return StrCompare((Char *)a, (Char *)b);
}

/* Records of `letters`, those in capitals deleted. */
static void run(const Char *letters, const Char *finds)
{
    DmOpenRef db;
    LocalID id;
    UInt16 i, at, n = StrLen(letters);
    MemHandle h;
    Char text[2], args[24];
    SortRecordInfoType info;

    DmCreateDatabase(0, "PLsortdel2", 'PLpb', 'DATA', false);
    id = DmFindDatabase(0, "PLsortdel2");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    for (i = 0; i < n; i++) {
        text[0] = letters[i];
        if (text[0] >= 'A' && text[0] <= 'Z')
            text[0] += 'a' - 'A';
        text[1] = 0;
        at = i;
        h = DmNewRecord(db, &at, 2);
        DmWrite(MemHandleLock(h), 0, text, 2);
        MemHandleUnlock(h);
        DmReleaseRecord(db, at, true);
    }
    for (i = 0; i < n; i++)
        if (letters[i] >= 'A' && letters[i] <= 'Z')
            DmDeleteRecord(db, i);
    for (i = 0; finds[i]; i++) {
        StrCopy(args, letters);
        StrCat(args, " find ");
        text[0] = finds[i];
        text[1] = 0;
        StrCat(args, text);
        MemSet(&info, sizeof info, 0);
        asked[0] = 0;
        at = DmFindSortPosition(db, text, &info, (DmComparF *)compare, 0);
        number("position", args, at);
        probe("asked", args, asked);
    }
    DmCloseDatabase(db);
    DmDeleteDatabase(0, id);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    run("abbD", "b");
    run("bbD", "b");
    run("abbDe", "bc");
    run("abbDb", "b");
    run("bDb", "ab");
    run("bDbc", "b");
    run("aCe", "bdf");
    run("acDe", "bdf");
    run("acDDe", "df");
    run("aCDe", "df");
    run("abCde", "cf");
    run("abCDe", "cf");
    probeEnd();
    return 0;
}
