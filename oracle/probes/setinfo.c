/*
 * DmSetDatabaseInfo and DmGetNextDatabaseByTypeCreator where a program is
 * careless: a name that is empty, 31 and 32 long, another database's, the
 * ROM's, its own; the same of a database in the ROM, with the other words
 * given; what of each is set after. A search that finds nothing: what is
 * left in the card, the ID and the state. MemHandleLock of a handle with
 * its top bit turned over.
 */

#include "probe.h"

static const Char *const long31 = "abcdefghijklmnopqrstuvwxyz01234";
static const Char *const long32 = "abcdefghijklmnopqrstuvwxyz012345";

static void tell(const Char *args, LocalID id, Err error)
{
    Char name[40];
    UInt16 attributes, version;
    UInt32 made, modified, backed, number, type, creator;
    Char *p = probeResult;

    p = probeNumber(p, error);
    *p++ = ' ';
    error = DmDatabaseInfo(0, id, name, &attributes, &version, &made, &modified, &backed, &number, 0, 0, &type, &creator);
    p = probeNumber(p, error);
    *p++ = ' ';
    StrCopy(p, name);
    p += StrLen(p);
    *p++ = ' ';
    p = probeHex(p, (UInt8 *) &attributes, 2);
    *p++ = ' ';
    p = probeNumber(p, version);
    *p++ = ' ';
    p = probeNumber(p, backed);
    *p++ = ' ';
    p = probeNumber(p, number);
    *p++ = ' ';
    p = probeHex(p, (UInt8 *) &type, 4);
    *p = 0;
    probe("info", args, probeResult);
}

static void name(const Char *args, LocalID id, const Char *to)
{
    UInt16 version = 77;
    UInt32 backed = 12345;

    tell(args, id, DmSetDatabaseInfo(0, id, to, 0, &version, 0, 0, &backed, 0, 0, 0, 0, 0));
}

static void seek(const Char *args, Boolean first, UInt32 type, UInt32 creator, Boolean latest)
{
    DmSearchStateType state;
    UInt16 card = 0x3A38, error;
    LocalID id = 0x12345678;
    Char *p = probeResult;

    MemSet(&state, sizeof state, first ? 0x55 : 0);
    error = DmGetNextDatabaseByTypeCreator(first, &state, type, creator, latest, &card, &id);
    p = probeNumber(p, error);
    *p++ = ' ';
    p = probeNumber(p, card);
    *p++ = ' ';
    probeNumber(p, id ? id == 0x12345678 ? 2 : 1 : 0);
    probe("sought", args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID one, two, rom;
    UInt32 type = 'zzzz', number = 500;
    UInt16 attributes = dmHdrAttrBackup, version = 9;
    MemHandle h;
    Char *at;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    DmCreateDatabase(0, "One of ours", 'PLpa', 'info', false);
    DmCreateDatabase(0, "Two of ours", 'PLpa', 'info', false);
    one = DmFindDatabase(0, "One of ours");
    two = DmFindDatabase(0, "Two of ours");
    rom = DmFindDatabase(0, "Buttons");
    tell("one", one, 0);
    tell("rom", rom, 0);
    name("empty", one, "");
    name("32 long", one, long32);
    name("the other's", one, "Two of ours");
    name("the ROM's", one, "Buttons");
    name("its own", one, "One of ours");
    name("31 long", one, long31);
    name("another", one, "Three of ours");
    name("rom to ours", rom, "Two of ours");
    name("rom its own", rom, "Buttons");
    name("rom another", rom, "Knobs");
    tell("rom words", rom, DmSetDatabaseInfo(0, rom, 0, &attributes, &version, 0, 0, 0, &number, 0, 0, &type, &type));
    tell("two words", two, DmSetDatabaseInfo(0, two, 0, &attributes, &version, 0, 0, 0, &number, 0, 0, &type, 0));
    seek("nothing", true, 'none', 'none', false);
    seek("nothing, latest", true, 'none', 'none', true);
    seek("no creator", true, 0, 'none', false);
    seek("something", true, 'panl', 0, false);
    h = MemHandleNew(10);
    at = MemHandleLock(h);
    MemHandleUnlock(h);
    probeNumber(probeResult, at == MemHandleLock((MemHandle) ((UInt32) h ^ 0x80000000)));
    probe("locked", "top bit", probeResult);
    probeNumber(probeResult, MemHandleSize((MemHandle) ((UInt32) h ^ 0x80000000)));
    probe("size", "top bit", probeResult);
    probeEnd();
    return 0;
}
