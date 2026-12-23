/*
 * More traps programs of the day call:
 *
 * * MemSetDebugMode(0), as AppMan calls it: its answer.
 * * DmGetAppInfoID of a database without application information and
 *   with, as PhoneLog and Food call it, beside DmDatabaseInfo's.
 * * DmFindSortPositionV10 of a database of "b", "d", "d" and "f", its
 *   comparator StrCompare of the two records, as HanMaki calls it: the
 *   place of "a", "c", "d" and "g", and each comparison's records and the
 *   number asked.
 * * LstSetTopItem of a list drawn, as LockMe and World Time call it: the
 *   top item, the screen, and the list drawn again.
 * * FplAToF of numbers written out, as WindDemo reads them, their signs,
 *   points and exponents, past the table of powers and past 32 bits: each
 *   float's first seven bytes.
 */

#include "probe.h"
#include "picture.h"

typedef struct {
    UInt32 man;
    Int16 exp;
    Int8 sign;
    Int8 unused;
} Fpl;

Err DebugMode(UInt16 flags) SYS_TRAP(0xA037);
LocalID AppInfoID(DmOpenRef db) SYS_TRAP(0xA07C);
UInt16 FindSortV10(DmOpenRef db, void *record, void *compar, Int16 other) SYS_TRAP(0xA07D);
void SetTopItem(ListPtr list, UInt16 item) SYS_TRAP(0xA2B5);
void AToF(Fpl *result, Char *s) SYS_TRAP(0xA0E2);
Err FplInit(void) SYS_TRAP(sysTrapFplInit);
void FplFree(void) SYS_TRAP(sysTrapFplFree);

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static const Char *seeking;

static Int16 compare(Char *a, Char *b, Int16 other)
{
    Char args[32];

    StrPrintF(args, "%s, %s with %s", seeking, a, b);
    number("compared", args, other);
    return StrCompare(a, b);
}

static void sorted(void)
{
    static const Char *names[] = {"b", "d", "d", "f"};
    static const Char *sought[] = {"a", "c", "d", "g"};
    LocalID id;
    DmOpenRef db;
    UInt16 i, at;
    MemHandle h;
    Char args[16];

    DmCreateDatabase(0, "ProbeSortV10", 'prbe', 'DATA', false);
    id = DmFindDatabase(0, "ProbeSortV10");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    number("DmGetAppInfoID", "none", AppInfoID(db));
    for (i = 0; i < 4; i++) {
        at = dmMaxRecordIndex;
        h = DmNewRecord(db, &at, 2);
        DmWrite(MemHandleLock(h), 0, names[i], 2);
        MemHandleUnlock(h);
        DmReleaseRecord(db, at, true);
    }
    for (i = 0; i < 4; i++) {
        seeking = sought[i];
        StrPrintF(args, "%s", sought[i]);
        number("DmFindSortPositionV10", args, FindSortV10(db, (void *)sought[i], (void *)compare, 7));
    }
    {
        MemHandle info = DmNewHandle(db, 8);
        LocalID infoID = MemHandleToLocalID(info), read;

        DmSetDatabaseInfo(0, id, 0, 0, 0, 0, 0, 0, 0, &infoID, 0, 0, 0);
        DmDatabaseInfo(0, id, 0, 0, 0, 0, 0, 0, 0, &read, 0, 0, 0);
        number("DmGetAppInfoID", "set, as DmDatabaseInfo's", AppInfoID(db) == read);
        number("DmGetAppInfoID", "set, not nought", AppInfoID(db) != 0);
    }
    DmCloseDatabase(db);
    DmDeleteDatabase(0, id);
}

static void floats(void)
{
    static const Char *texts[] = {"0", "1", "1.5", "-2.25", "123456789", "0.1",
        "3.14159", "1e3", "2.5E-2", "abc", "", "12abc", " 7", "+4", "-0", "1.", ".5",
        "99999999999", "0.000001", "1e-3", "2.5e-2", "1e+3", "1e", "1e99", "1e-99",
        "1e100", "1e-100", "5e-101", "1.2.3", "--1", "-", "1e3x", "0.5e1", "4294967295",
        "2147483648", "3000000000", "2147483647", "1e-5e2", "12345678901234567890",
        "0.12345678901", "1e010", "-.5e-1"};
    UInt16 i;
    Fpl f;

    FplInit();
    for (i = 0; i < sizeof texts / sizeof texts[0]; i++) {
        MemSet(&f, sizeof f, 0);
        AToF(&f, (Char *)texts[i]);
        probeHex(probeResult, (UInt8 *)&f, 7);
        probe("FplAToF", texts[i][0] ? texts[i] : "empty", probeResult);
    }
    FplFree();
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormPtr form;
    ListPtr list;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    number("MemSetDebugMode", "0", DebugMode(0));
    sorted();
    floats();
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    list = (ListPtr)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 2));
    SetTopItem(list, 4);
    number("LstSetTopItem", "top after", list->topItem);
    picture("set");
    LstDrawList(list);
    picture("drawn again");
    SetTopItem(list, 7);
    number("LstSetTopItem", "top after 7", list->topItem);
    probeEnd();
    return 0;
}
