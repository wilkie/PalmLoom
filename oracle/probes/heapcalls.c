/*
 * What system calls make, free and change in the dynamic heap, as
 * heapwalk walks it: databases created, opened, opened again and closed,
 * features set and taken away, the clipboard, an unsaved and a saved
 * preference, a resource got, windows and bits saved, each call and every chunk after it that was not there as it is
 * before it, by its place from the heap's start, size with its header,
 * bytes over, locks, owner and handle's place; and those gone.
 */

#include "probe.h"

MemPtr MemHeapPtr(UInt16 heapID) SYS_TRAP(sysTrapMemHeapPtr);

#define MOST 90

static UInt32 before[MOST][3], after[MOST][3];
static UInt16 had, has;

static UInt16 walk(UInt32 (*to)[3])
{
    UInt8 *heap = MemHeapPtr(0), *at = heap + 12 + 4L * *(UInt16 *)(heap + 6);
    UInt16 n = 0;

    while ((*(UInt32 *)at & 0xFFFFFFL) && n < MOST) {
        if (!(*at & 0x80)) {
            to[n][0] = at - heap;
            to[n][1] = ((UInt32 *)at)[0] & 0x0FFFFFFFL;
            to[n++][2] = ((UInt32 *)at)[1];
        }
        at += *(UInt32 *)at & 0xFFFFFFL;
    }
    return n;
}

static Char *next(Char *p, Int32 value)
{
    p = probeNumber(p, value);
    *p++ = ' ';
    *p = 0;
    return p;
}

static Boolean in(UInt32 *chunk, UInt32 (*among)[3], UInt16 count)
{
    UInt16 i;

    for (i = 0; i < count; i++)
        if (among[i][0] == chunk[0] && among[i][1] == chunk[1] && among[i][2] == chunk[2])
            return true;
    return false;
}

static void tell(const Char *call)
{
    UInt16 i;
    Char *p = probeResult;

    has = walk(after);
    *p = 0;
    for (i = 0; i < had; i++)
        if (!in(before[i], after, has)) {
            *p++ = '-';
            p = next(p, before[i][0]);
        }
    for (i = 0; i < has; i++)
        if (!in(after[i], before, had)) {
            UInt32 back = (after[i][2] & 0xFFFFFFL) * 2;

            *p++ = '+';
            p = next(p, after[i][0]);
            p = next(p, after[i][1] & 0xFFFFFFL);
            p = next(p, after[i][1] >> 24);
            p = next(p, after[i][2] >> 28);
            p = next(p, after[i][2] >> 24 & 15);
            p = next(p, back ? (Int32)(after[i][0] - back) : -1);
        }
    probe("heap", call, probeResult);
    had = walk(before);
}

UInt32 PilotMain(UInt16 cmd, void *params, UInt16 flags)
{
    LocalID one, two;
    DmOpenRef a, b, c;
    UInt16 i, error, size = 4;
    UInt32 value = 5;
    MemHandle h;
    WinHandle window, bits;
    RectangleType r;
    EventType event;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    WinEraseWindow();
    had = walk(before);
    tell("nothing");
    DmCreateDatabase(0, "Heap one", 'heap', 'data', false);
    tell("DmCreateDatabase");
    DmCreateDatabase(0, "Heap two", 'heap', 'rsrc', true);
    tell("DmCreateDatabase resources");
    one = DmFindDatabase(0, "Heap one");
    two = DmFindDatabase(0, "Heap two");
    tell("DmFindDatabase");
    a = DmOpenDatabase(0, one, dmModeReadWrite);
    tell("DmOpenDatabase");
    b = DmOpenDatabase(0, two, dmModeReadWrite);
    tell("DmOpenDatabase two");
    c = DmOpenDatabase(0, one, dmModeReadOnly);
    tell("DmOpenDatabase one again");
    DmCloseDatabase(c);
    tell("DmCloseDatabase again");
    i = 0;
    h = DmNewRecord(a, &i, 20);
    tell("DmNewRecord");
    DmReleaseRecord(a, i, true);
    DmRemoveRecord(a, 0);
    tell("DmRemoveRecord");
    h = DmNewResource(b, 'test', 1, 20);
    tell("DmNewResource");
    DmReleaseResource(h);
    h = DmGetResource('test', 1);
    MemHandleLock(h);
    tell("DmGetResource locked");
    MemHandleUnlock(h);
    DmReleaseResource(h);
    DmCloseDatabase(b);
    tell("DmCloseDatabase two");
    DmCloseDatabase(a);
    tell("DmCloseDatabase one");
    a = DmOpenDatabaseByTypeCreator('data', 'heap', dmModeReadOnly);
    tell("DmOpenDatabaseByTypeCreator");
    DmCloseDatabase(a);
    tell("DmCloseDatabase");
    for (i = 0; i < 6; i++) {
        FtrSet('heap', i, 7);
        tell("FtrSet");
    }
    FtrSet('heap', 0, 8);
    tell("FtrSet again");
    FtrSet('hebp', 0, 8);
    tell("FtrSet another's");
    FtrSet('hebp', 1, 8);
    tell("FtrSet another's");
    FtrGet('heap', 1, &value);
    tell("FtrGet");
    for (i = 0; i < 6; i++) {
        FtrUnregister('heap', i);
        tell("FtrUnregister");
    }
    FtrUnregister('hebp', 1);
    tell("FtrUnregister another's");
    FtrUnregister('hebp', 0);
    tell("FtrUnregister another's");
    ClipboardAddItem(clipboardText, "abcdefghij", 10);
    tell("ClipboardAddItem 10");
    ClipboardAddItem(clipboardText, "abc", 3);
    tell("ClipboardAddItem 3");
    ClipboardAddItem(clipboardText, "abc", 0);
    tell("ClipboardAddItem 0");
    ClipboardAddItem(clipboardBitmap, "abcdefghij", 10);
    tell("ClipboardAddItem bitmap");
    PrefSetAppPreferences('heap', 0, 1, &value, 4, false);
    tell("PrefSetAppPreferences unsaved");
    PrefGetAppPreferences('heap', 0, &value, &size, false);
    tell("PrefGetAppPreferences unsaved");
    PrefSetAppPreferences('heap', 0, 1, &value, 4, true);
    tell("PrefSetAppPreferences saved");
    PrefSetAppPreferences('heap', 0, 1, NULL, 0, true);
    PrefSetAppPreferences('heap', 0, 1, NULL, 0, false);
    tell("PrefSetAppPreferences away");
    EvtGetEvent(&event, 0);
    tell("EvtGetEvent");
    EvtAddEventToQueue(&event);
    EvtGetEvent(&event, 0);
    tell("EvtAddEventToQueue");
    window = WinCreateOffscreenWindow(40, 20, screenFormat, &error);
    tell("WinCreateOffscreenWindow 40 20");
    WinDeleteWindow(window, false);
    tell("WinDeleteWindow");
    RctSetRectangle(&r, 10, 10, 30, 30);
    bits = WinSaveBits(&r, &error);
    tell("WinSaveBits 30 30");
    WinRestoreBits(bits, 10, 10);
    tell("WinRestoreBits");
    window = WinCreateWindow(&r, simpleFrame, false, false, &error);
    tell("WinCreateWindow");
    WinDeleteWindow(window, false);
    tell("WinDeleteWindow");
    SndPlaySystemSound(sndClick);
    tell("SndPlaySystemSound");
    DmDeleteDatabase(0, one);
    DmDeleteDatabase(0, two);
    tell("DmDeleteDatabase");
    ClipboardAddItem(clipboardText, "", 0);
    probeEnd();
    return 0;
}
