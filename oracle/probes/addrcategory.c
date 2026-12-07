/*
 * The Address Book's category list and the System's Edit Categories, as
 * Memo Pad's and the To Do List's are (case:memocategory,
 * case:todocategory): the host taps the list view's category trigger,
 * pictured; Business, pictured; the trigger and Edit Categories..., a row
 * lower for QuickList, pictured; New, Home typed, OK, pictured; OK,
 * pictured; the trigger, pictured, and Home, pictured; then Applications, which stops it (oracle/host/record.lua). AddressDB before
 * and after: its records' attributes and IDs, and their bytes by size
 * and CRC only, for they are the ROM's; its application info by size and
 * CRC, and its fourth category's name, the one typed. Screens by hash
 * only.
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

static void addresses(const Char *when)
{
    DmOpenRef db = DmOpenDatabaseByTypeCreator('DATA', 'addr', dmModeReadOnly);
    UInt16 count, i, attr;
    UInt32 unique, size, modifications = 0;
    LocalID id;
    UInt16 card;
    MemHandle h;
    Char args[32], *p;
    UInt8 *bytes;

    probeNote(when);
    number("opened", when, db != 0);
    if (!db)
        return;
    DmOpenDatabaseInfo(db, &id, 0, 0, &card, 0);
    DmDatabaseInfo(card, id, 0, 0, 0, 0, 0, 0, &modifications, 0, 0, 0, 0);
    number("modifications", when, (Int32)modifications);
    count = DmNumRecords(db);
    number("records", when, count);
    for (i = 0; i < count; i++) {
        StrCopy(args, "record ");
        probeNumber(args + 7, i);
        attr = 0;
        unique = 0;
        DmRecordInfo(db, i, &attr, &unique, 0);
        number("attributes", args, attr);
        /* Only the low twelve bits: the rest is the system's, and
         * differs between the ROMs (case:datamgr). */
        number("unique", args, (Int32)(unique & 0xFFF));
        h = DmQueryRecord(db, i);
        if (!h)
            continue;
        size = MemHandleSize(h);
        bytes = MemHandleLock(h);
        p = probeNumber(probeResult, (Int32)size);
        *p++ = ' ';
        probeNumber(p, (Int32)crc32(bytes, (UInt16)size));
        probe("hashed", args, probeResult);
        MemHandleUnlock(h);
    }
    DmCloseDatabase(db);
}

/* AddressDB's application info, where its categories are: its size and CRC,
 * for the names in it are the ROM's; and the fourth category's name, the
 * one the probe typed. */
static void categories(void)
{
    DmOpenRef db = DmOpenDatabaseByTypeCreator('DATA', 'addr', dmModeReadOnly);
    LocalID id, info = 0;
    UInt16 card;
    UInt8 *p;
    Char name[dmCategoryLength], *q;

    if (!db)
        return;
    DmOpenDatabaseInfo(db, &id, 0, 0, &card, 0);
    DmDatabaseInfo(card, id, 0, 0, 0, 0, 0, 0, 0, &info, 0, 0, 0);
    number("app info", "", info != 0);
    if (info) {
        p = MemLocalIDToLockedPtr(info, card);
        q = probeNumber(probeResult, (Int32)MemPtrSize(p));
        *q++ = ' ';
        probeNumber(q, (Int32)crc32(p, (UInt16)MemPtrSize(p)));
        probe("app info hashed", "", probeResult);
        MemPtrUnlock(p);
    }
    CategoryGetName(db, 3, name);
    probe("category", "3", name);
    DmCloseDatabase(db);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID addr;
    UInt32 result = 0;
    Err err;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    addresses("before");
    addr = DmFindDatabase(0, "Address Book");
    if (!addr) {
        probeEnd();
        return 0;
    }

    probeNote("launch");
    ask(145, 5, 2000);
    pictureLater("categories", 3000);
    ask(110, 17, 3500);
    pictureLater("business", 4500);
    ask(145, 5, 5000);
    ask(110, 61, 6000);
    pictureLater("edit", 7000);
    ask(45, 147, 7500);
    probe("key", "type Home after 8500", "0");
    ask(20, 147, 9500);
    pictureLater("added", 10500);
    ask(17, 147, 11000);
    pictureLater("closed", 12000);
    ask(145, 5, 12500);
    pictureLater("listed", 13500);
    ask(110, 28, 14000);
    pictureLater("home", 15000);
    ask(14, 175, 15500);
    err = SysAppLaunch(0, addr, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");

    addresses("after");
    categories();

    probeEnd();
    return 0;
}
