/*
 * DmSearchResource with two databases of resources open: by type and ID,
 * and by handle, those of each, one in both, one of the program's, one of
 * the system's, and none; its index, and whose the reference it gives is.
 */

#include "probe.h"

static DmOpenRef first, second;

static void add(DmOpenRef db, UInt32 type, UInt16 id)
{
    DmReleaseResource(DmNewResource(db, type, id, 10));
}

static void search(const Char *name, UInt32 type, UInt16 id, MemHandle handle)
{
    DmOpenRef found = (DmOpenRef)1;
    UInt16 index = DmSearchResource(type, id, handle, &found);
    Char *p = probeNumber(probeResult, index);

    *p++ = ' ';
    StrCopy(p, found == 0 ? "nil" : found == first ? "first" : found == second ? "second" : "another");
    probe("DmSearchResource", name, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID one, two;
    MemHandle handle;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    DmCreateDatabase(0, "PLsearch1", 'PLpb', 'DATA', true);
    DmCreateDatabase(0, "PLsearch2", 'PLpb', 'DATA', true);
    one = DmFindDatabase(0, "PLsearch1");
    two = DmFindDatabase(0, "PLsearch2");
    first = DmOpenDatabase(0, one, dmModeReadWrite);
    add(first, 'aaaa', 1);
    add(first, 'bbbb', 2);
    add(first, 'both', 3);
    second = DmOpenDatabase(0, two, dmModeReadWrite);
    add(second, 'cccc', 1);
    add(second, 'both', 3);
    search("aaaa 1", 'aaaa', 1, 0);
    search("bbbb 2", 'bbbb', 2, 0);
    search("cccc 1", 'cccc', 1, 0);
    search("both 3", 'both', 3, 0);
    search("none", 'aaaa', 2, 0);
    search("code 1", 'code', 1, 0);
    handle = DmGetResourceIndex(first, 1);
    search("first's by handle", 0, 0, handle);
    handle = DmGetResourceIndex(first, DmFindResource(first, 'both', 3, 0));
    search("first's both by handle", 0, 0, handle);
    handle = DmGetResourceIndex(second, 0);
    search("second's by handle", 0, 0, handle);
    handle = DmGetResource('code', 1);
    search("the program's by handle", 0, 0, handle);
    DmCloseDatabase(second);
    search("cccc 1, closed", 'cccc', 1, 0);
    search("both 3, one closed", 'both', 3, 0);
    DmCloseDatabase(first);
    DmDeleteDatabase(0, one);
    DmDeleteDatabase(0, two);
    probeEnd();
    return 0;
}
