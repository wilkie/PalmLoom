/*
 * The Date Book's Phone Lookup choosing from a list: "Call " typed into
 * its day view, keys queued before it is launched, which makes an
 * appointment of no time and leaves no word at the insertion point; then
 * the host taps Menu, Options and Phone Lookup. The Address Book shows
 * its lookup form, both addresses the reset leaves listed, pictured; the
 * host taps the first, pictured when the Look Up's blinking insertion
 * point is off, and Add, which pastes its company and phone at the
 * insertion point, the appointment grown; pictured; then Applications,
 * which stops it (oracle/host/record.lua). DatebookDB after: its record's
 * size and hash, the probe's words and the ROM's address in it. Screens
 * by hash only.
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

static void database(const Char *name)
{
    LocalID id = DmFindDatabase(0, name);
    UInt32 type = 0, creator = 0;
    UInt16 attributes = 0;

    number("found", name, id != 0);
    if (!id)
        return;
    DmDatabaseInfo(0, id, 0, &attributes, 0, 0, 0, 0, 0, 0, 0, &type, &creator);
    number("type", name, (Int32)type);
    number("creator", name, (Int32)creator);
    number("attributes", name, attributes);
}

static void records(const Char *name)
{
    LocalID id = DmFindDatabase(0, name);
    DmOpenRef db;
    UInt16 i, n, attr;
    UInt32 size;
    MemHandle h;
    UInt8 *bytes;
    Char args[16];

    if (!id)
        return;
    db = DmOpenDatabase(0, id, dmModeReadOnly);
    if (!db)
        return;
    n = DmNumRecords(db);
    number("records", name, n);
    for (i = 0; i < n; i++) {
        StrCopy(args, "record ");
        probeNumber(args + 7, i);
        DmRecordInfo(db, i, &attr, 0, 0);
        number("attr", args, attr);
        h = DmQueryRecord(db, i);
        if (!h)
            continue;
        size = MemHandleSize(h);
        bytes = MemHandleLock(h);
        /* The ROM's address is in it: by size and hash only. The flags'
           low byte, byte 7, is reserved, and the Date Book leaves in it
           what its stack had: not the OS's, so hashed as nought. */
        {
            static UInt8 copy[200];
            UInt16 n = size < sizeof(copy) ? (UInt16)size : (UInt16)sizeof(copy);
            MemMove(copy, bytes, n);
            if (n > 7)
                copy[7] = 0;
            MemHandleUnlock(h);
            number("size", args, (Int32)size);
            number("hash", args, (Int32)crc32(copy, n));
        }
    }
    DmCloseDatabase(db);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID datebook;
    UInt32 result = 0;
    Err err;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    probeNote("find");
    database("Date Book");
    datebook = DmFindDatabase(0, "Date Book");
    if (!datebook) {
        probeEnd();
        return 0;
    }

    probeNote("launch");
    {
        const Char *c;
        for (c = "Call "; *c; c++)
            EvtEnqueueKey(*c, 0, 0);
    }
    ask(14, 206, 2000);
    ask(90, 6, 3500);
    ask(100, 52, 5000);
    pictureLater("lookup", 6300);
    ask(40, 22, 6500);
    pictureLater("chosen", 7200);
    ask(92, 152, 8500);
    pictureLater("added", 9800);
    ask(14, 175, 10500);
    err = SysAppLaunch(0, datebook, sysAppLaunchFlagNewGlobals,
                       sysAppLaunchCmdNormalLaunch, 0, &result);
    number("launched", "", err);
    number("result", "", (Int32)result);
    picture("after");
    database("DatebookDB");
    records("DatebookDB");

    probeEnd();
    return 0;
}
