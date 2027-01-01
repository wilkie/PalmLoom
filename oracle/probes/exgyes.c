/*
 * ExgDisconnect after a failed ExgPut, as exgput has it, its alert that
 * asks whether to turn beam receiving on answered Yes, twice: what it
 * answers, the system's preferences before and after, each that changed,
 * and the saved and unsaved preferences' sizes and modification numbers.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"
#include <ExgMgr.h>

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

/* The socket's bytes, but its three pointers at the end, addresses. */
static void bytesOf(const Char *args, const ExgSocketType *socket)
{
    probeHex(probeResult, (const UInt8 *)socket, sizeof *socket - 12);
    probe("socket", args, probeResult);
}

static UInt32 kept[64];

static void preferences(const Char *when, Boolean first)
{
    Char *p = probeResult;
    UInt16 i, version, kinds;
    UInt32 value, modified;
    LocalID id;

    *p = 0;
    for (i = 0; i < 64; i++) {
        value = PrefGetPreference(i);
        if (!first && value != kept[i]) {
            p = probeNumber(p, i);
            *p++ = ':';
            p = probeNumber(p, kept[i]);
            *p++ = '>';
            p = probeNumber(p, value);
            *p++ = ' ';
            *p = 0;
        }
        kept[i] = value;
    }
    probe("changed", when, probeResult);
    for (kinds = 0; kinds < 2; kinds++) {
        id = DmFindDatabase(0, kinds ? "Saved Preferences" : "Unsaved Preferences");
        modified = 0;
        if (id)
            DmDatabaseInfo(0, id, 0, 0, &version, 0, 0, 0, &modified, 0, 0, 0, 0);
        number(kinds ? "saved modified" : "unsaved modified", when, modified);
    }
}

static void disconnect(const Char *name, ExgSocketType *socket, Err err, Int16 x)
{
    UInt32 began = TimGetTicks();

    probeNote(name);
    pictureLater(name, 1500);
    pictureLater("after the tap", 4000);
    ask(x, 146, 2000);
    ask(20, 150, 5000);
    number("disconnect", name, ExgDisconnect(socket, err));
    number("half seconds", name, (TimGetTicks() - began + 25) / 50);
    picture(name);
    bytesOf(name, socket);
    preferences(name, false);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    ExgSocketType socket;
    Err err;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    MemSet(&socket, sizeof socket, 0);
    socket.description = "A memo";
    socket.name = "memo.txt";
    socket.target = 'memo';
    preferences("before", true);
    ask(20, 150, 1500);
    err = ExgPut(&socket);
    number("put", "", err);
    disconnect("yes", &socket, err, 20);
    disconnect("yes again", &socket, err, 20);
    disconnect("no after", &socket, err, 66);
    ask(20, 150, 1500);
    number("put", "again", ExgPut(&socket));
    probeEnd();
    return 0;
}
