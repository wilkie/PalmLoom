/*
 * 150 calls on the resources of two open databases in a pseudo-random
 * order, seed 3: made, more than one of a type and ID among them,
 * resized, given another type and ID, detached and attached to the other,
 * removed, and sought by type, ID, index and handle, in one database and
 * in all. Each record is the step and the numbers asked for; the answer
 * and the last error; the database's modification number and its
 * resources, each by type, ID, size and first byte.
 */

#include "probe.h"

static UInt32 seed = 3UL;

static UInt16 any(UInt16 below)
{
    seed = seed * 1103515245UL + 12345;
    return (UInt16)((seed >> 16) % below);
}

static Char *next(Char *p, Int32 value)
{
    p = probeNumber(p, value);
    *p++ = ' ';
    *p = 0;
    return p;
}

static const UInt32 types[4] = { 'zooA', 'zooB', 'tSTR', 'zooC' };
static const Char *const names[2] = { "Zoo resources", "Zoo others" };
static DmOpenRef dbs[2];
static LocalID ids[2];

/* A handle's place: its database and index, or that it is none of theirs. */
static Int32 place(MemHandle h)
{
    UInt16 which, i;

    if (!h)
        return -1;
    for (which = 0; which < 2; which++)
        for (i = 0; i < DmNumResources(dbs[which]); i++) {
            LocalID chunk = 0;

            DmResourceInfo(dbs[which], i, NULL, NULL, &chunk);
            if (chunk == MemHandleToLocalID(h))
                return which * 100 + i;
        }
    return -2;
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static Char args[60];
    UInt16 step, i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    for (i = 0; i < 2; i++) {
        DmCreateDatabase(0, names[i], 'rndm', 'rsrc', true);
        ids[i] = DmFindDatabase(0, names[i]);
        dbs[i] = DmOpenDatabase(0, ids[i], dmModeReadWrite);
    }
    for (step = 0; step < 150; step++) {
        UInt16 which = any(2), call = any(24), type = any(4), id = any(5), value = any(200), has, at, error;
        DmOpenRef db = dbs[which], found = NULL;
        UInt32 wanted = types[type], changes = 0;
        UInt16 number = 1000 + id;
        Int32 answer = -1;
        MemHandle h = NULL;
        const Char *name;
        Char *p = args;

        has = DmNumResources(db);
        at = has ? any(has) : 0;
        if (!has)
            call = 0;
        p = next(p, step);
        p = next(p, which);
        p = next(p, at);
        p = next(p, type);
        p = next(p, id);
        next(p, value);
        switch (call) {
        case 0: case 1: case 2: case 3: case 4: case 5:
            name = "DmNewResource";
            if (has >= 9) {
                name = "too many";
                break;
            }
            h = DmNewResource(db, wanted, number, value + 1);
            if (h) {
                DmSet(MemHandleLock(h), 0, value + 1, (UInt8)(step * 3));
                MemHandleUnlock(h);
                answer = place(h);
                DmReleaseResource(h);
            }
            break;
        case 6: case 7:
            name = "DmRemoveResource";
            answer = DmRemoveResource(db, at);
            break;
        case 8: case 9:
            name = "DmSetResourceInfo";
            answer = DmSetResourceInfo(db, at, value & 1 ? &wanted : NULL, value & 2 ? &number : NULL);
            break;
        case 10: case 11:
            name = "DmResizeResource";
            h = DmGetResourceIndex(db, at);
            answer = place(DmResizeResource(h, value + 1));
            DmReleaseResource(h);
            break;
        case 12: case 13: case 14:
            name = "DmDetachResource";
            if (DmNumResources(dbs[value & 1]) >= 9)
                break;
            answer = DmDetachResource(db, at, &h);
            if (h)
                answer = answer * 1000 + DmAttachResource(dbs[value & 1], h, wanted, number);
            break;
        case 15:
            name = "DmFindResourceType";
            answer = DmFindResourceType(db, wanted, value % 4);
            break;
        case 16:
            name = "DmFindResource";
            answer = DmFindResource(db, wanted, number, NULL);
            break;
        case 17:
            name = "DmFindResource by handle";
            h = DmGetResourceIndex(dbs[value & 1], 0);
            answer = h ? DmFindResource(db, wanted, number, h) : -5;
            if (h)
                DmReleaseResource(h);
            break;
        case 18: case 19:
            name = "DmSearchResource";
            answer = DmSearchResource(wanted, number, NULL, &found);
            answer = answer * 10 + (found == dbs[0] ? 1 : found == dbs[1] ? 2 : 0);
            break;
        case 20: case 21:
            name = "DmGetResource";
            h = DmGetResource(wanted, number);
            answer = place(h);
            if (h)
                DmReleaseResource(h);
            break;
        case 22:
            name = "DmGet1Resource";
            h = DmGet1Resource(wanted, number);
            answer = place(h);
            if (h)
                DmReleaseResource(h);
            break;
        default:
            name = "opened again";
            DmCloseDatabase(db);
            dbs[which] = DmOpenDatabase(0, ids[which], dmModeReadWrite);
            answer = DmNumResources(dbs[which]);
            break;
        }
        error = DmGetLastErr();
        DmDatabaseInfo(0, ids[which], NULL, NULL, NULL, NULL, NULL, NULL, &changes, NULL, NULL, NULL, NULL);
        p = next(probeResult, answer);
        p = next(p, error);
        p = next(p, changes);
        for (i = 0; i < DmNumResources(dbs[which]); i++) {
            DmResType kind = 0;
            DmResID had = 0;

            DmResourceInfo(dbs[which], i, &kind, &had, NULL);
            h = DmGetResourceIndex(dbs[which], i);
            *p++ = (Char)kind;
            p = probeNumber(p, had - 1000);
            *p++ = ':';
            p = probeNumber(p, MemHandleSize(h));
            *p++ = ':';
            p = next(p, *(UInt8 *)MemHandleLock(h));
            MemHandleUnlock(h);
            DmReleaseResource(h);
        }
        probe(name, args, probeResult);
    }
    for (i = 0; i < 2; i++) {
        DmCloseDatabase(dbs[i]);
        DmDeleteDatabase(0, ids[i]);
    }
    probeEnd();
    return 0;
}
