/*
 * DmDatabaseProtect: databases protected, one twice, one that is not
 * there, and each asked for less often again; after each the error, what
 * deleting the first says, but where it would, and the dynamic heap's free
 * bytes. First the three the system protects itself: how many ask and the
 * card, by name, and what deleting it says. Then one open and protected deleted, and one deleted at last.
 */

#include "probe.h"

static LocalID ids[2];

static void report(const Char *what, Err err, Boolean attempt)
{
    UInt32 left, most;
    Char *p = probeNumber(probeResult, err);

    *p++ = ' ';
    p = probeNumber(p, attempt ? DmDeleteDatabase(0, ids[0]) : -1);
    *p++ = ' ';
    MemHeapFreeBytes(0, &left, &most);
    probeNumber(p, left);
    probe(what, "", probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    DmOpenRef db;
    UInt8 *entries;
    UInt16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    entries = MemHandleLock(*(MemHandle *)0x28A);
    for (i = 0; i < MemPtrSize(entries); i += 6) {
        LocalID id = *(LocalID *)(entries + i + 2);
        Char name[dmDBNameLength], *p;

        DmDatabaseInfo(0, id, name, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
        p = probeHex(probeResult, entries + i, 2);
        *p++ = ' ';
        probeNumber(p, DmDeleteDatabase(0, id));
        probe("entries", name, probeResult);
    }
    MemPtrUnlock(entries);
    DmCreateDatabase(0, "PLprotect1", 'PLpb', 'DATA', false);
    DmCreateDatabase(0, "PLprotect2", 'PLpb', 'DATA', false);
    ids[0] = DmFindDatabase(0, "PLprotect1");
    ids[1] = DmFindDatabase(0, "PLprotect2");
    report("made", 0, false);
    report("let go, not protected", DmDatabaseProtect(0, ids[0], false), false);
    report("protected", DmDatabaseProtect(0, ids[0], true), true);
    report("the other", DmDatabaseProtect(0, ids[1], true), true);
    report("again", DmDatabaseProtect(0, ids[0], true), true);
    report("card 1", DmDatabaseProtect(1, ids[0], true), true);
    report("none there", DmDatabaseProtect(0, 0x12345678, true), true);
    report("let go", DmDatabaseProtect(0, ids[0], false), true);
    db = DmOpenDatabase(0, ids[0], dmModeReadWrite);
    report("open", 0, true);
    DmCloseDatabase(db);
    report("let go again", DmDatabaseProtect(0, ids[0], false), false);
    report("deleted", 0, true);
    report("other let go", DmDatabaseProtect(0, ids[1], false), false);
    ids[0] = ids[1];
    report("other deleted", 0, true);
    report("none there let go", DmDatabaseProtect(0, 0x12345678, false), false);
    DmDatabaseProtect(1, DmFindDatabase(0, "PLprotect1"), false);
    probeEnd();
    return 0;
}
