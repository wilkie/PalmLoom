/*
 * The scroll button in the Address Book: twenty addresses added after
 * the ROM's two, a name alone each, "Zeta 01" to "Zeta 20", Unfiled. The
 * Address Book launched, its list pictured; the host presses the scroll
 * button down, pictured; down again, at the list's end, pictured; up,
 * pictured. It taps the first address, its view pictured; presses down,
 * pictured; up, pictured; then Applications, which stops it
 * (oracle/host/record.lua). Each press is two keys (case:buttonpress).
 * The list is pictured when the Look Up field's insertion point is off,
 * as in case:address. Screens by hash only.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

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

static void button(const Char *which, Int32 after)
{
    Char args[40];

    StrCopy(args, "press ");
    StrCat(args, which);
    StrCat(args, " after ");
    probeNumber(args + StrLen(args), after);
    probe("button", args, "50");
}

/* Twenty addresses, a name alone, "Zeta 01" to "Zeta 20", after the
 * ROM's two, Unfiled: the phones' labels as the ROM's records have them,
 * work, home, fax, other and e-mail, the first shown. */
static void add(void)
{
    DmOpenRef db;
    LocalID id = DmFindDatabase(0, "AddressDB");
    UInt16 i;

    db = DmOpenDatabase(0, id, dmModeReadWrite);
    for (i = 1; i <= 20; i++) {
        UInt8 record[24] = {0x00, 0x04, 0x32, 0x10, 0x00, 0x00, 0x00, 0x01, 0x00};
        UInt16 at = dmMaxRecordIndex;
        MemHandle h;

        StrCopy((Char *)record + 9, "Zeta ");
        record[14] = '0' + i / 10;
        record[15] = '0' + i % 10;
        record[16] = 0;
        h = DmNewRecord(db, &at, 17);
        DmWrite(MemHandleLock(h), 0, record, 17);
        MemHandleUnlock(h);
        DmReleaseRecord(db, at, true);
    }
    number("records", "", DmNumRecords(db));
    DmCloseDatabase(db);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID memo;
    UInt32 result = 0;
    Err err;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    add();
    memo = DmFindDatabase(0, "Address Book");
    if (!memo) {
        probeEnd();
        return 0;
    }

    probeNote("launch");
    pictureLater("launch", 1850);
    button("down", 2500);
    pictureLater("down", 3350);
    button("down", 4000);
    pictureLater("down2", 4850);
    button("up", 5500);
    pictureLater("up", 6350);
    ask(40, 23, 7000);
    pictureLater("view", 8000);
    button("down", 8500);
    pictureLater("viewdown", 9500);
    button("up", 10000);
    pictureLater("viewup", 11000);
    ask(14, 175, 11500);
    err = SysAppLaunch(0, memo, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");
    probeEnd();
    return 0;
}
