/*
 * DmNewResource and DmRemoveResource in a database of resources the probe
 * makes: the modification number and the storage heap's free bytes after
 * each step; a resource 'abcd' 1 of 5 bytes made, its handle's size,
 * written by DmWrite and released; 'abcd' 2 of 3; 'wxyz' 1 of 4; then the
 * first removed by DmRemoveResource, its error; then 'abcd' 1 made again,
 * of 6; each time the resources in order by DmResourceInfo; then
 * DmFindResource of each; then the database deleted.
 */

#include "probe.h"

static DmOpenRef ref;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void state(const Char *when)
{
    LocalID id = 0;
    UInt32 modification = 0, free = 0, largest = 0;
    UInt16 n, i;
    Char *q = probeResult;

    DmOpenDatabaseInfo(ref, &id, 0, 0, 0, 0);
    DmDatabaseInfo(0, id, 0, 0, 0, 0, 0, 0, &modification, 0, 0, 0, 0);
    number("modification", when, (Int32)modification);
    MemHeapFreeBytes(1, &free, &largest);
    number("free", when, (Int32)free);
    n = DmNumResources(ref);
    for (i = 0; i < n; i++) {
        DmResType type = 0;
        DmResID resID = 0;

        DmResourceInfo(ref, i, &type, &resID, 0);
        *q++ = (Char)(type >> 24);
        *q++ = (Char)(type >> 16);
        *q++ = (Char)(type >> 8);
        *q++ = (Char)type;
        *q++ = (Char)('0' + resID);
        *q++ = ' ';
    }
    *q = 0;
    probe("order", when, probeResult);
}

static void make(DmResType type, DmResID id, UInt32 size, const Char *when)
{
    MemHandle h = DmNewResource(ref, type, id, size);
    UInt8 bytes[8] = {1, 2, 3, 4, 5, 6, 7, 8};

    number("given", when, h != 0);
    if (h) {
        void *p = MemHandleLock(h);

        number("size", when, (Int32)MemHandleSize(h));
        number("written", when, DmWrite(p, 0, bytes, size));
        MemHandleUnlock(h);
        number("released", when, DmReleaseResource(h));
    }
    state(when);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    DmCreateDatabase(0, "Res", 'PLvc', 'rsrc', true);
    ref = DmOpenDatabase(0, DmFindDatabase(0, "Res"), dmModeReadWrite);
    state("made");
    make('abcd', 1, 5, "abcd 1");
    make('abcd', 2, 3, "abcd 2");
    make('wxyz', 1, 4, "wxyz 1");
    number("removed", "abcd 1", DmRemoveResource(ref, 0));
    state("removed");
    make('abcd', 1, 6, "abcd 1 again");
    number("find", "abcd 1", (Int16)DmFindResource(ref, 'abcd', 1, 0));
    number("find", "wxyz 1", (Int16)DmFindResource(ref, 'wxyz', 1, 0));
    DmCloseDatabase(ref);
    number("deleted", "", DmDeleteDatabase(0, DmFindDatabase(0, "Res")));
    probeEnd();
    return 0;
}
