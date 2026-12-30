/*
 * SysCreateDataBaseList of more than one database, not looked up: the
 * panels, the applications, every database of the System's creator, the
 * reset's own data; then with six databases of the probe's making among
 * them, two of them of one type and creator and different versions, two of
 * the same version, of which only one is listed where no creator is given:
 * not looked up, looked up, and with the creator given. Each list's names in
 * its order, and their versions.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void list(const Char *which, UInt32 type, UInt32 creator, Boolean lookup)
{
    UInt16 count = 0xBEEF, i;
    MemHandle h = 0;
    SysDBListItemType *items;
    Boolean made;

    probeNote(which);
    made = SysCreateDataBaseList(type, creator, &count, &h, lookup);
    number("made", "", made);
    number("count", "", count);
    if (!made)
        return;
    number("size", "", (Int32)MemHandleSize(h));
    items = (SysDBListItemType *)MemHandleLock(h);
    for (i = 0; i < count; i++) {
        probe("name", "", items[i].name);
        number("version", items[i].name, items[i].version);
    }
    MemHandleUnlock(h);
    MemHandleFree(h);
}

static void make(const Char *name, UInt32 creator, UInt32 type, UInt16 version)
{
    LocalID id;

    DmCreateDatabase(0, name, creator, type, false);
    id = DmFindDatabase(0, name);
    DmSetDatabaseInfo(0, id, 0, 0, &version, 0, 0, 0, 0, 0, 0, 0, 0);
}

static void discard(const Char *name)
{
    DmDeleteDatabase(0, DmFindDatabase(0, name));
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    list("panels", 'panl', 0, false);
    list("applications", 'appl', 0, false);
    list("psys", 0, 'psys', false);
    list("psys looked up", 0, 'psys', true);
    list("none", 'zzzz', 0, false);
    make("Bee", 'bbbb', 'tttt', 1);
    make("ant", 'aaaa', 'tttt', 3);
    make("Cat", 'bbbb', 'tttt', 2);
    make("dog", 'cccc', 'tttt', 5);
    make("Eel", 'cccc', 'tttt', 5);
    make("fox", 'dddd', 'tttt', 1);
    list("made", 'tttt', 0, false);
    list("made looked up", 'tttt', 0, true);
    list("made of a creator", 'tttt', 'bbbb', false);
    list("made of a creator looked up", 'tttt', 'cccc', true);
    list("any of a creator", 0, 'bbbb', true);
    discard("Bee");
    discard("ant");
    discard("Cat");
    discard("dog");
    discard("Eel");
    discard("fox");
    probeEnd();
    return 0;
}
