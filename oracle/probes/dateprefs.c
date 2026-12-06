/*
 * The Date Book's Preferences, the ROM's: launched on its day view, the
 * host taps Menu, Options and Preferences, and pictures the dialog; taps
 * the start's up arrow and the end's down arrow, picturing each; checks
 * the alarm preset, and pictures it when its field's blinking insertion
 * point is off, as the time shows on the reference (no picture can share
 * the time, and ours never draws it); opens the alarm sound's popup,
 * whose items the Date Book draws itself, from SndCreateMidiList, and
 * pictures it; chooses the third sound and pictures that; taps OK and
 * pictures the day view; opens Preferences again and pictures what it
 * kept; and taps Applications, which stops it
 * (oracle/host/record.lua). DatebookDB after.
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
    UInt32 size, k;
    MemHandle h;
    UInt8 *bytes;
    Char args[16], *p;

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
        p = probeResult;
        for (k = 0; k < size && k < 100; k++) {
            /* The flags' low byte is reserved, and the Date Book leaves
               in it what its stack had: not the OS's, not recorded. */
            if (k == 7) {
                *p++ = '-';
                *p++ = '-';
                continue;
            }
            *p++ = "0123456789ABCDEF"[bytes[k] >> 4];
            *p++ = "0123456789ABCDEF"[bytes[k] & 15];
        }
        *p = 0;
        MemHandleUnlock(h);
        probe("bytes", args, probeResult);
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
    ask(14, 206, 1500);
    ask(90, 6, 3000);
    ask(100, 30, 4500);
    pictureLater("prefs", 6000);
    ask(150, 22, 6500);
    pictureLater("start up", 8000);
    ask(150, 50, 8500);
    pictureLater("end down", 10000);
    ask(9, 74, 10500);
    pictureLater("alarm", 12250);
    ask(115, 90, 13000);
    pictureLater("sound", 14500);
    ask(110, 108, 15000);
    pictureLater("chosen", 16500);
    ask(18, 148, 17000);
    pictureLater("ok", 18500);
    ask(14, 206, 19000);
    ask(90, 6, 20500);
    ask(100, 30, 22000);
    pictureLater("again", 23500);
    ask(14, 175, 24000);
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
