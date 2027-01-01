/*
 * More of what no other recording reached, by the coverage of a full
 * replay: a file read by negative sizes, by none, and destructively over
 * its blocks; a window off the screen there is no room for; a bitmap with
 * a table of colours; FntWordWrapReverseNLines of no lines; a database of
 * resources opened to read and to write, each resource's kind and number
 * set, one past the last, and one detached past the last; a table of text
 * whose row edited grows past its foot, rows below it; and the memory
 * calls of chunks they are not for: a handle asked of a pointer's chunk,
 * an owner past the last, the card of a chunk of the dynamic heap, a card
 * there is not, a write past a record's end. The form is in unrun2.rcp.
 */

#include "alerts.h"
#include "picture.h"

extern Err playSmf(void *channel, UInt8 command, UInt8 *tune, void *options, void *range, void *callbacks, Boolean wait)
    SYS_TRAP(sysTrapSndPlaySmf);

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void readOf(FileHand file, const Char *name, Int32 size, Int32 count)
{
    static UInt8 bytes[300];
    Err error = 99;

    MemSet(bytes, sizeof bytes, 0);
    number("FileRead", name, FileRead(file, bytes, size, count, &error));
    number("its error", name, error);
    probeHex(probeResult, bytes, 6);
    probe("read", name, probeResult);
    number("FileTell", name, FileTell(file, 0, &error));
}

static void files(void)
{
    static UInt8 block[500];
    FileHand file;
    Int32 size = -1;
    Err error = 99;
    UInt16 i;

    for (i = 0; i < sizeof block; i++)
        block[i] = (UInt8)(i * 7);
    file = FileOpen(0, "Unrun2", 'DATA', 'PLpr', fileModeReadWrite, &error);
    for (i = 0; i < 20; i++)
        FileWrite(file, block, 1, sizeof block, &error);
    number("FileWrite", "twenty", error);
    number("FileWrite", "a negative count", FileWrite(file, block, 1, -3, &error));
    number("its error", "a negative count", error);
    FileClose(file);
    file = FileOpen(0, "Unrun2", 'DATA', 'PLpr', fileModeReadOnly, &error);
    readOf(file, "ten", 1, 10);
    readOf(file, "a negative size", -1, 10);
    readOf(file, "a negative count", 1, -10);
    readOf(file, "none", 1, 0);
    readOf(file, "threes", 3, 7);
    number("FileClose", "", FileClose(file));
    file = FileOpen(0, "Unrun2", 'DATA', 'PLpr', fileModeUpdate, &error);
    number("FileControl", "destructive", FileControl(fileOpDestructiveReadMode, file, 0, 0));
    for (i = 0; i < 32; i++) {
        static UInt8 some[300];

        number("FileRead", "destructive", FileRead(file, some, 1, 300, &error));
        number("FileTell", "destructive", FileTell(file, &size, 0));
        number("its size", "destructive", size);
        i += 3;
    }
    for (i = 0; i < 30; i++) {
        static UInt8 some[300];

        FileRead(file, some, 1, 300, &error);
    }
    number("its error", "past all", error);
    number("FileTell", "past all", FileTell(file, &size, 0));
    number("its size", "past all", size);
    number("FileClose", "destructive", FileClose(file));
    FileDelete(0, "Unrun2");
}

static void windows(void)
{
    /* Eight by four, a table of two colours before its bits. */
    static const UInt16 coloured[] = { 8, 4, 2, 0x4000, 0x0101, 0, 0, 0, 2, 0x00FF, 0xFFFF, 0x0100, 0x0000,
        0xF000, 0x0F00, 0xAA00, 0x5500 };
    Err error = 99;
    WindowType *window;

    window = (WindowType *)WinCreateOffscreenWindow(160, 3200, screenFormat, &error);
    number("WinCreateOffscreenWindow", "no room", window != 0);
    number("its error", "no room", error);
    window = (WindowType *)WinCreateOffscreenWindow(160, 1, screenFormat, &error);
    number("WinCreateOffscreenWindow", "one row", window != 0);
    number("its error", "one row", error);
    if (window)
        WinDeleteWindow((WinHandle)window, false);
    WinDrawBitmap((BitmapPtr)coloured, 40, 60);
    picture("coloured");
}

static void wrapped(void)
{
    static const Char text[] = "one two three four five six seven eight";
    UInt16 lines, position, wanted;

    for (wanted = 0; wanted < 4; wanted++) {
        lines = wanted;
        position = 30;
        FntWordWrapReverseNLines(text, 50, &lines, &position);
        number("lines", "back", wanted * 1000L + lines);
        number("position", "back", position);
    }
    lines = 9;
    position = 30;
    FntWordWrapReverseNLines(text, 50, &lines, &position);
    number("lines", "nine back", lines);
    number("position", "nine back", position);
}

static void resources(void)
{
    LocalID id;
    DmOpenRef db;
    MemHandle h = 0;
    UInt32 kind = 'next';
    UInt16 to = 77, i;

    DmCreateDatabase(0, "Unrun2 R", 'PLpr', 'rsrc', true);
    id = DmFindDatabase(0, "Unrun2 R");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    for (i = 0; i < 3; i++) {
        h = DmNewResource(db, 'kind', 10 + i, 20);
        DmReleaseResource(h);
    }
    ALERTS("DmSetResourceInfo", "to write", DmSetResourceInfo(db, 1, &kind, &to));
    ALERTS("DmSetResourceInfo", "past the last", DmSetResourceInfo(db, 9, &kind, &to));
    number("DmGetLastErr", "past the last", DmGetLastErr());
    ALERTS("DmDetachResource", "past the last", DmDetachResource(db, 9, &h));
    number("DmGetLastErr", "detached past the last", DmGetLastErr());
    number("DmFindResource", "set", (Int16)DmFindResource(db, 'next', 77, 0));
    DmCloseDatabase(db);
    db = DmOpenDatabase(0, id, dmModeReadOnly);
    ALERTS("DmSetResourceInfo", "to read", DmSetResourceInfo(db, 0, &kind, &to));
    number("DmGetLastErr", "to read", DmGetLastErr());
    ALERTS("DmRemoveResource", "to read", DmRemoveResource(db, 0));
    number("DmGetLastErr", "removed, to read", DmGetLastErr());
    ALERTS("DmNewResource", "to read", DmNewResource(db, 'kind', 20, 20) != 0);
    ALERTS("DmDetachResource", "to read", DmDetachResource(db, 0, &h));
    number("DmNumResources", "to read", DmNumResources(db));
    DmCloseDatabase(db);
    DmDeleteDatabase(0, id);
}

static MemHandle texts[4];

static Err load(void *t, Int16 row, Int16 column, Boolean editable, MemHandle *text,
                Int16 *offset, Int16 *size, FieldType *f)
{
    *text = texts[row];
    *offset = 0;
    *size = (Int16)MemHandleSize(texts[row]);
    return 0;
}

static void tableRows(const Char *name, TableType *table)
{
    Char *p = probeResult;
    Int16 i;

    for (i = 0; i < 4; i++) {
        p = probeNumber(p, TblGetRowHeight(table, i));
        *p++ = ' ';
        p = probeNumber(p, TblRowInvalid(table, i));
        *p++ = ' ';
        p = probeNumber(p, TblRowUsable(table, i));
        *p++ = ' ';
    }
    *p = 0;
    probe("rows", name, probeResult);
    picture(name);
}

static void table(FormType *form)
{
    TableType *t = (TableType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1101));
    static const Char *const more[] = { "two", "three", "four", "five", "six" };
    EventType e;
    Int16 i, quiet;
    const Char *c;

    for (i = 0; i < 4; i++) {
        texts[i] = MemHandleNew(8);
        StrCopy((Char *)MemHandleLock(texts[i]), "row");
        MemHandleUnlock(texts[i]);
        TblSetItemStyle(t, i, 0, textTableItem);
        TblSetRowHeight(t, i, 11);
        TblSetRowID(t, i, i);
    }
    TblSetColumnUsable(t, 0, true);
    TblSetLoadDataProcedure(t, 0, (TableLoadDataFuncType *)load);
    TblDrawTable(t);
    tableRows("drawn", t);
    probe("pen", "tap 20 86 after 100", "150");
    for (i = -1; i < 5; i++) {
        if (i >= 0) {
            EvtEnqueueKey('\n', 0, 0);
            for (c = more[i]; *c; c++)
                EvtEnqueueKey(*c, 0, 0);
        }
        for (quiet = 0; quiet < (i < 0 ? 40 : 6);) {
            EvtGetEvent(&e, 2);
            if (e.eType == nilEvent)
                quiet++;
            else
                FrmHandleEvent(form, &e);
        }
        InsPtEnable(false);
        tableRows(i < 0 ? "tapped" : more[i], t);
        InsPtEnable(true);
    }
    TblReleaseFocus(t);
    tableRows("released", t);
}

static void memory(void)
{
    UInt8 *p = (UInt8 *)MemPtrNew(30);
    MemHandle h = MemHandleNew(30);
    UInt8 *at = (UInt8 *)MemHandleLock(h);
    UInt32 size;

    number("MemPtrRecoverHandle", "a handle's", MemPtrRecoverHandle(at) == h);
    ALERTS("MemPtrSetOwner", "15", MemPtrSetOwner(p, 15));
    ALERTS("MemPtrSetOwner", "20", MemPtrSetOwner(p, 20));
    ALERTS("MemPtrRecoverHandle", "a pointer's", MemPtrRecoverHandle(p));
    ALERTS("MemPtrCardNo", "the dynamic heap's", MemPtrCardNo(p));
    ALERTS("MemHandleCardNo", "the dynamic heap's", MemHandleCardNo(h));
    ALERTS("DmWrite", "past the end", DmWrite(at, 25, p, 10));
    ALERTS("DmWrite", "to the end", DmWrite(at, 20, p, 10));
    ALERTS("SndPlaySmf", "a duration, no options", playSmf(0, 2, p, 0, 0, 0, false));
    ALERTS("MemCardInfo", "card 1", MemCardInfo(1, 0, 0, 0, 0, &size, 0, 0));
}

static Int16 compared(void *a, void *b, Int16 other, SortRecordInfoPtr aInfo, SortRecordInfoPtr bInfo, MemHandle appInfo)
{
    return 0;
}

/* Rectangles of less than no height or width, black on white and white on black. */
static void negative(void)
{
    static const Int16 sizes[][2] = { { 10, 0 }, { 10, -1 }, { 10, -5 }, { 10, -12 }, { 0, 6 }, { -1, 6 }, { -6, 6 }, { -6, -5 } };
    RectangleType r, vacated;
    Int16 i;
    Char *p = probeResult;

    RctSetRectangle(&r, 0, 40, 160, 100);
    WinEraseRectangle(&r, 0);
    RctSetRectangle(&r, 0, 90, 160, 40);
    WinDrawRectangle(&r, 0);
    for (i = 0; i < 8; i++) {
        RctSetRectangle(&r, 8 + i * 19, 65, sizes[i][0], sizes[i][1]);
        WinDrawRectangle(&r, 0);
        RctSetRectangle(&r, 8 + i * 19, 110, sizes[i][0], sizes[i][1]);
        WinEraseRectangle(&r, 0);
    }
    picture("negative");
    for (i = 0; i < 8; i++) {
        RctSetRectangle(&r, 8 + i * 19, 65, sizes[i][0], sizes[i][1]);
        WinInvertRectangle(&r, 0);
    }
    picture("negative, inverted");
    RctSetRectangle(&r, 10, 100, 30, 20);
    WinScrollRectangle(&r, winUp, 0, &vacated);
    p = probeNumber(p, vacated.topLeft.x);
    *p++ = ' ';
    p = probeNumber(p, vacated.topLeft.y);
    *p++ = ' ';
    p = probeNumber(p, vacated.extent.x);
    *p++ = ' ';
    p = probeNumber(p, vacated.extent.y);
    *p = 0;
    probe("WinScrollRectangle", "by none", probeResult);
}

/* What is refused of a database open to read only, and what is fatal. */
static void readOnly(void)
{
    LocalID id;
    DmOpenRef db;
    UInt16 index = 0, attributes = 0;
    UInt32 size = 20;
    MemHandle h;

    DmCreateDatabase(0, "Unrun2 D", 'PLpr', 'DATA', false);
    id = DmFindDatabase(0, "Unrun2 D");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    for (index = 0; index < 3; index++) {
        UInt16 at = index;

        DmNewRecord(db, &at, size);
        DmReleaseRecord(db, at, true);
    }
    DmCloseDatabase(db);
    db = DmOpenDatabase(0, id, dmModeReadOnly);
    index = 0;
    ALERTS("DmNewRecord", "to read", DmNewRecord(db, &index, 10) != 0);
    ALERTS("DmRemoveRecord", "to read", DmRemoveRecord(db, 0));
    ALERTS("DmRemoveRecord", "to read, past the last", DmRemoveRecord(db, 9));
    ALERTS("DmDeleteRecord", "to read", DmDeleteRecord(db, 0));
    ALERTS("DmArchiveRecord", "to read", DmArchiveRecord(db, 0));
    ALERTS("DmDetachRecord", "to read", DmDetachRecord(db, 0, &h));
    ALERTS("DmMoveRecord", "to read", DmMoveRecord(db, 0, 2));
    ALERTS("DmSetRecordInfo", "to read", DmSetRecordInfo(db, 0, &attributes, 0));
    ALERTS("DmResizeRecord", "to read", DmResizeRecord(db, 0, 30) != 0);
    ALERTS("DmRemoveSecretRecords", "to read", DmRemoveSecretRecords(db));
    ALERTS("DmMoveCategory", "to read", DmMoveCategory(db, 1, 0, true));
    ALERTS("DmDeleteCategory", "to read", DmDeleteCategory(db, 0));
    ALERTS("DmQuickSort", "to read", DmQuickSort(db, (DmComparF *)compared, 0));
    ALERTS("DmInsertionSort", "to read", DmInsertionSort(db, (DmComparF *)compared, 0));
    number("DmNumRecords", "to read", DmNumRecords(db));
    DmCloseDatabase(db);
    DmDeleteDatabase(0, id);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    /* Before any call is thrown out of, which may leave the memory reserved. */
    table(form);
    negative();
    alertsOpen();
    files();
    windows();
    wrapped();
    resources();
    memory();
    readOnly();
    alertsClose();
    probeEnd();
    return 0;
}
