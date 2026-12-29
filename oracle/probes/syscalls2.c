/*
 * 250 calls in a pseudo-random order, seed 4, of the managers a
 * program keeps things with: preferences saved and not, features, the
 * clipboard, a resource database, a database's categories and the event
 * queue; each call, what it answers, and the dynamic heap's free bytes
 * after it.
 */

#include "probe.h"

static UInt32 seed = 4UL;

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

UInt32 PilotMain(UInt16 cmd, void *params, UInt16 flags)
{
    static Char args[60], names[8][12] = { "Business", "Personal", "Alpha", "beta", "Zed", "", "alpha", "M" };
    static UInt8 bytes[64];
    LocalID dataID, resID, info;
    DmOpenRef data, res;
    UInt16 step, at;
    UInt32 most, left;
    MemHandle h;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    if (DmCreateDatabase(0, "Random data", 'rndm', 'data', false) || DmCreateDatabase(0, "Random res", 'rndm', 'rsrc', true))
        return 0;
    dataID = DmFindDatabase(0, "Random data");
    resID = DmFindDatabase(0, "Random res");
    data = DmOpenDatabase(0, dataID, dmModeReadWrite);
    res = DmOpenDatabase(0, resID, dmModeReadWrite);
    h = DmNewHandle(data, sizeof(AppInfoType));
    DmSet(MemHandleLock(h), 0, sizeof(AppInfoType), 0);
    MemHandleUnlock(h);
    info = MemHandleToLocalID(h);
    DmSetDatabaseInfo(0, dataID, NULL, NULL, NULL, NULL, NULL, NULL, NULL, &info, NULL, NULL, NULL);
    for (at = 0; at < 4; at++)
        CategorySetName(data, at, names[at]);
    for (step = 0; step < 250; step++) {
        UInt16 call = any(32), a = any(8), b = any(4), size = any(50), value;
        Int32 answer = 0;
        const Char *name;
        Char *p = args;
        EventType event;
        UInt32 word = 0;

        p = next(p, step);
        p = next(p, a);
        p = next(p, b);
        next(p, size);
        MemSet(bytes, sizeof bytes, 0xEE);
        p = probeResult;
        *p = 0;
        switch (call) {
        case 0:
        case 1:
        case 2:
            name = "PrefSetAppPreferences";
            MemSet(bytes, sizeof bytes, step);
            PrefSetAppPreferences('rndm', b, step, size ? bytes : NULL, size, a & 1);
            break;
        case 3:
        case 4:
        case 5:
            name = "PrefGetAppPreferences";
            at = size;
            answer = PrefGetAppPreferences('rndm', b, bytes, &at, a & 1);
            p = next(p, at);
            p = probeHex(p, bytes, 6);
            *p++ = ' ';
            break;
        case 6:
            name = "PrefGetAppPreferences size";
            at = 0;
            answer = PrefGetAppPreferences('rndm', b, NULL, &at, a & 1);
            p = next(p, at);
            break;
        case 7:
        case 8:
            name = "FtrSet";
            answer = FtrSet('rndm' + (a & 1), b, step * 1000L);
            break;
        case 9:
        case 10:
            name = "FtrGet";
            answer = FtrGet('rndm' + (a & 1), b, &word);
            if (!answer)
                p = next(p, word);
            break;
        case 11:
            name = "FtrUnregister";
            answer = FtrUnregister('rndm' + (a & 1), b);
            break;
        case 12:
            name = "FtrGetByIndex";
            {
                UInt32 creator = 0;

                at = 0;
                answer = FtrGetByIndex(size / 2, a & 1, &creator, &at, &word);
                if (!answer) {
                    p = probeHex(p, (UInt8 *)&creator, 4);
                    *p++ = ' ';
                    p = next(p, at);
                }
            }
            break;
        case 13:
        case 14:
            name = "ClipboardAddItem";
            MemSet(bytes, sizeof bytes, 'a' + step % 26);
            ClipboardAddItem(b == 3 ? clipboardBitmap : clipboardText, bytes, size);
            break;
        case 15:
            name = "ClipboardGetItem";
            at = 0xEEEE;
            h = ClipboardGetItem(b == 3 ? clipboardBitmap : clipboardText, &at);
            answer = h != NULL;
            p = next(p, at);
            if (h) {
                p = next(p, MemHandleSize(h));
                p = next(p, at ? *(UInt8 *)MemHandleLock(h) : 0);
                if (at)
                    MemHandleUnlock(h);
            }
            break;
        case 16:
        case 17:
            name = "DmNewResource";
            if (DmNumResources(res) < 10) {
                h = DmNewResource(res, 'raaa' + b, a, size + 1);
                answer = h != NULL;
                if (h) {
                    DmSet(MemHandleLock(h), 0, size + 1, step);
                    MemHandleUnlock(h);
                    DmReleaseResource(h);
                }
            }
            break;
        case 18:
            name = "DmFindResource";
            answer = DmFindResource(res, 'raaa' + b, a, NULL);
            break;
        case 19:
            name = "DmFindResourceType";
            answer = DmFindResourceType(res, 'raaa' + b, a & 3);
            break;
        case 20:
            name = "DmRemoveResource";
            if (DmNumResources(res))
                answer = DmRemoveResource(res, any(DmNumResources(res)));
            break;
        case 21:
            name = "DmGet1Resource";
            h = DmGet1Resource('raaa' + b, a);
            answer = h ? (Int32)MemHandleSize(h) : -1;
            if (h) {
                p = next(p, *(UInt8 *)MemHandleLock(h));
                MemHandleUnlock(h);
                DmReleaseResource(h);
            }
            break;
        case 22:
        case 23:
            name = "CategorySetName";
            CategorySetName(data, 1 + a, size < 10 ? NULL : names[any(8)]);
            break;
        case 24:
            name = "CategoryGetName";
            MemSet(bytes, sizeof bytes, 0);
            CategoryGetName(data, size < 10 ? dmAllCategories : a, (Char *)bytes);
            p = probeHex(p, bytes, 10);
            *p++ = ' ';
            break;
        case 25:
            name = "CategoryFind";
            answer = CategoryFind(data, names[a]);
            break;
        case 26:
            name = "CategoryGetNext";
            at = 0;
            if (DmNumRecords(data) < 10) {
                h = DmNewRecord(data, &at, 4);
                value = a;
                DmSetRecordInfo(data, at, &value, NULL);
                DmReleaseRecord(data, at, true);
            }
            answer = CategoryGetNext(data, size < 10 ? dmAllCategories : 1 + b);
            break;
        case 27:
            name = "CategoryTruncateName";
            StrCopy((Char *)bytes, names[a]);
            CategoryTruncateName((Char *)bytes, size);
            p = probeHex(p, bytes, 10);
            *p++ = ' ';
            break;
        case 28:
        case 29:
            name = "EvtAddEventToQueue";
            MemSet(&event, sizeof event, 0);
            event.eType = firstUserEvent + b;
            event.screenX = a;
            event.data.generic.datum[0] = step;
            if (a & 1)
                EvtAddEventToQueue(&event);
            else
                EvtAddUniqueEventToQueue(&event, size & 1, size & 2);
            break;
        default:
            name = "EvtGetEvent";
            EvtGetEvent(&event, 0);
            answer = event.eType;
            if (event.eType >= firstUserEvent) {
                p = next(p, event.screenX);
                p = next(p, event.data.generic.datum[0]);
            }
        }
        p = next(p, answer);
        MemHeapFreeBytes(0, &left, &most);
        *p++ = '|';
        p = next(p, left);
        next(p, most);
        probe(name, args, probeResult);
    }
    for (at = 0; at < 4; at++) {
        PrefSetAppPreferences('rndm', at, 0, NULL, 0, true);
        PrefSetAppPreferences('rndm', at, 0, NULL, 0, false);
    }
    DmCloseDatabase(data);
    DmCloseDatabase(res);
    DmDeleteDatabase(0, dataID);
    DmDeleteDatabase(0, resID);
    probeEnd();
    return 0;
}
