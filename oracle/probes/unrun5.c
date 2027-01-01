/*
 * More of what no recording reached: a list's items dragged over and past
 * its ends at one leap; a repeating button's pen off it and back; a stream
 * one of whose blocks is spoilt, and one written as the storage is
 * full; where the program's code resource is; and an event dispatched to a form with no handler. The form is in
 * unrun5.rcp.
 */

#include "alerts.h"
#include "picture.h"
#include <FileStream.h>

#define LIST 1501
#define BUTTON 1502

extern MemPtr heapPtr(UInt16 heap) SYS_TRAP(sysTrapMemHeapPtr);

static Int16 repeats;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

/* The events that come till it has been quiet, all but nil and the pen's
 * moves named; a repeating button's counted. */
static void events(const Char *name, FormType *form, Int16 quiet)
{
    static Char kinds[160];
    Char *p = kinds;
    EventType e;
    Int16 last = 0;

    repeats = 0;
    while (quiet > 0) {
        EvtGetEvent(&e, 5);
        if (e.eType == nilEvent) {
            quiet--;
            continue;
        }
        if (SysHandleEvent(&e))
            continue;
        if (e.eType == ctlRepeatEvent)
            repeats++;
        if (e.eType != penMoveEvent && e.eType != last && p < kinds + 130) {
            p = probeNumber(p, e.eType);
            *p++ = ' ';
        }
        last = e.eType;
        FrmHandleEvent(form, &e);
    }
    *p = 0;
    probe("events", name, kinds);
}

static void drags(FormType *form)
{
    static const Char *const strokes[] = {
        "stroke 40,66 40,120 after 100",
        "stroke 40,66 40,20 after 100",
        "stroke 40,45 140,120 40,120 after 100",
        "stroke 40,45 140,60 40,66 after 100",
    };
    static const Char *const long_[] = { "100", "100", "600", "600" };
    ListType *list = FrmGetObjectPtr(form, FrmGetObjectIndex(form, LIST));
    Int16 i;

    for (i = 0; i < 4; i++) {
        LstSetSelection(list, 3);
        LstSetTopItem(list, 2);
        LstDrawList(list);
        probe("pen", strokes[i], long_[i]);
        events(strokes[i], form, 25);
        number("LstGetSelection", strokes[i], LstGetSelection(list));
        picture(strokes[i]);
    }
}

static void button(FormType *form)
{
    probe("pen", "stroke 50,132 50,110 50,132 after 100", "600");
    events("off and back", form, 25);
    number("repeats, any", "off and back", repeats > 0);
    picture("off and back");
    probe("pen", "stroke 50,132 120,110 after 100", "300");
    events("off", form, 25);
    picture("off");
}

/* An answer, and the error by pointer and of FileError. */
static void answered(const Char *function, const Char *args, Int32 value, Err error, FileHand f)
{
    Char *p = probeNumber(probeResult, value);

    *p++ = ' ';
    p = probeNumber(p, error);
    *p++ = ' ';
    probeNumber(p, FileError(f));
    probe(function, args, probeResult);
}

static void told(const Char *args, FileHand f)
{
    Int32 size = -1;
    Err error = 99;
    Int32 at = FileTell(f, &size, &error);

    number("FileTell", args, at);
    number("its size", args, size);
}

static UInt8 *data;

/* A stream's two records' attributes, as it is open. */
static void blocks(const Char *args, DmOpenRef db)
{
    UInt16 i, attributes;
    Char *p = probeResult;

    for (i = 0; i < DmNumRecords(db); i++) {
        attributes = 0;
        DmRecordInfo(db, i, &attributes, 0, 0);
        p = probeNumber(p, attributes);
        *p++ = ' ';
    }
    *p = 0;
    probe("attributes", args, probeResult);
}

/* A stream's second block made no block. */
static void spoilt(void)
{
    Err error = 99;
    DmOpenRef db = 0;
    Int32 length = sizeof db, value;
    UInt32 none = 0;
    MemHandle h;
    FileHand f = FileOpen(0, "PLspoilt", 'strm', 'PLpr', fileModeReadWrite, &error);

    value = FileWrite(f, data, 1, 6000, &error);
    answered("FileWrite", "6000", value, error, f);
    FileControl(fileOpGetOpenDbRef, f, &db, &length);
    blocks("written", db);
    FileSeek(f, 0, fileOriginBeginning);
    blocks("sought", db);
    value = FileRead(f, data, 1, 10, &error);
    answered("FileRead", "10", value, error, f);
    blocks("read", db);
    h = DmQueryRecord(db, 1);
    DmWrite(MemHandleLock(h), 0, &none, 4);
    MemHandleUnlock(h);
    FileSeek(f, 4000, fileOriginBeginning);
    error = 99;
    value = FileRead(f, data, 1, 500, &error);
    answered("FileRead", "into the spoilt", value, error, f);
    told("into the spoilt", f);
    blocks("into the spoilt", db);
    FileClearerr(f);
    FileSeek(f, 5000, fileOriginBeginning);
    error = 99;
    value = FileWrite(f, data, 1, 50, &error);
    answered("FileWrite", "in the spoilt", value, error, f);
    told("in the spoilt", f);
    FileClearerr(f);
    answered("FileTruncate", "100", FileTruncate(f, 100), 0, f);
    told("truncated", f);
    blocks("truncated", db);
    number("FileClose", "", FileClose(f));
    number("FileDelete", "", FileDelete(0, "PLspoilt"));
}

/* The storage filled by records smaller and smaller, and a stream there
 * before written on, and one made. */
static void full(void)
{
    Err error = 99;
    FileHand f = FileOpen(0, "PLfull", 'strm', 'PLpr', fileModeReadWrite, &error), g;
    DmOpenRef db;
    LocalID id;
    UInt32 size;
    Int32 value;
    Int16 i;

    value = FileWrite(f, data, 1, 100, &error);
    answered("FileWrite", "100", value, error, f);
    DmCreateDatabase(0, "PLfill", 'PLpr', 'fill', false);
    id = DmFindDatabase(0, "PLfill");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    for (size = 60000; size >= 2000; size /= 2) {
        for (i = 0; i < 200; i++) {
            UInt16 at = dmMaxRecordIndex;

            if (!DmNewRecord(db, &at, size))
                break;
            DmReleaseRecord(db, at, false);
        }
        number("DmGetLastErr", "filled", DmGetLastErr());
        number("records", "filled", DmNumRecords(db));
    }
    {
        UInt16 at = dmMaxRecordIndex;

        number("DmNewRecord", "0 bytes", DmNewRecord(db, &at, 0) != 0);
        number("DmGetLastErr", "0 bytes", DmGetLastErr());
    }
    number("DmResizeRecord", "grown, full", DmResizeRecord(db, 0, 64000) != 0);
    number("DmGetLastErr", "grown, full", DmGetLastErr());
    number("its size", "grown, full", MemHandleSize(DmQueryRecord(db, 0)));
    error = 99;
    value = FileWrite(f, data, 1, 8000, &error);
    answered("FileWrite", "8000, full", value, error, f);
    told("full", f);
    error = 99;
    g = FileOpen(0, "PLmore", 'strm', 'PLpr', fileModeReadWrite, &error);
    number("FileOpen", "full", g != 0);
    number("its error", "full", error);
    if (g) {
        value = FileWrite(g, data, 100, 80, &error);
        answered("FileWrite", "80 of 100, full", value, error, g);
        told("more", g);
        number("FileClose", "more", FileClose(g));
    }
    number("FileClose", "full", FileClose(f));
    DmCloseDatabase(db);
    number("DmDeleteDatabase", "the filling", DmDeleteDatabase(0, id));
    FileDelete(0, "PLfull");
    FileDelete(0, "PLmore");
}

/* A record locked, grown past where it can be. */
static void locked(void)
{
    LocalID id;
    DmOpenRef db;
    UInt16 at = 0;
    MemHandle h;

    DmCreateDatabase(0, "PLlock", 'PLpr', 'lock', false);
    id = DmFindDatabase(0, "PLlock");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    h = DmNewRecord(db, &at, 20);
    at = 1;
    DmNewRecord(db, &at, 20);
    MemHandleLock(h);
    ALERTS("DmResizeRecord", "locked", DmResizeRecord(db, 0, 5000) != 0);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;
    EventType e;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1500);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    drags(form);
    button(form);
    {
        MemHandle h = DmGet1Resource('code', 1);
        UInt32 code = (UInt32)MemHandleLock(h) & 0xFFFFFF, here;

        asm("lea %%pc@(0),%0" : "=a"(here));
        here &= 0xFFFFFF;

        number("here", "within code 1", here >= code && here < code + MemHandleSize(h));
        MemHandleUnlock(h);
        DmReleaseResource(h);
        number("the display's bits", "from heap 0",
            (UInt32)WinGetDisplayWindow()->displayAddrV20 - (UInt32)heapPtr(0));
    }
    data = MemPtrNew(8000);
    MemSet(data, 8000, 'a');
    spoilt();
    full();
    MemPtrFree(data);
    MemSet(&e, sizeof e, 0);
    alertsOpen();
    ALERTS("FrmDispatchEvent", "no handler", FrmDispatchEvent(&e));
    e.eType = frmOpenEvent;
    e.data.frmOpen.formID = 99;
    ALERTS("FrmDispatchEvent", "open, no such form", FrmDispatchEvent(&e));
    e.data.frmOpen.formID = 1500;
    ALERTS("FrmDispatchEvent", "open, no handler", FrmDispatchEvent(&e));
    locked();
    alertsClose();
    probeEnd();
    return 0;
}
