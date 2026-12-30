/*
 * The Exchange Manager's calls on a Palm III with no infrared hardware,
 * none after an ExgPut: ExgConnect, ExgGet, ExgAccept, ExgSend, ExgReceive,
 * and ExgDisconnect, of a socket of no library and of one:
 * each's answer, the error by pointer and the socket after. An alert any
 * shows is let go of by a tap on its button. There is no ExgControl: its
 * place in 3.0's table is ExgNotifyReceive's.
 */

#define PICTURE_LATER
#include "alerts.h"
#include "picture.h"
#include <ExgMgr.h>

static void fresh(UInt16 library);
static void after(const Char *when, UInt32 since);

static ExgSocketType socket;
static UInt8 buffer[32];

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

/* A tap to come, on an alert's one button or first. */
static void ask(Int32 after)
{
    Char args[40];

    StrCopy(args, "tap 20 150 after ");
    probeNumber(args + StrLen(args), after);
    probe("pen", args, "200");
}

/* The alert that turns receiving on or not: its second button. */
static void askSecond(Int32 after)
{
    Char args[40];

    StrCopy(args, "tap 66 146 after ");
    probeNumber(args + StrLen(args), after);
    probe("pen", args, "200");
}

static void others(void)
{
    UInt32 since;

    fresh(2);
    since = TimGetTicks();
    ALERTS("ExgDisconnect", "no error", ExgDisconnect(&socket, 0));
    after("ExgDisconnect", since);
    fresh(2);
    pictureLater("disconnect after an error", 1000);
    askSecond(1500);
    since = TimGetTicks();
    ALERTS("ExgDisconnect", "error 5377", ExgDisconnect(&socket, 5377));
    after("ExgDisconnect 5377", since);
}

static void fresh(UInt16 library)
{
    EvtFlushPenQueue();
    MemSet(&socket, sizeof socket, 0);
    socket.description = "A memo";
    socket.name = "memo.txt";
    socket.target = 'memo';
    socket.libraryRef = library;
}

static void after(const Char *when, UInt32 since)
{
    probeHex(probeResult, (const UInt8 *)&socket, sizeof socket - 12);
    probe("socket", when, probeResult);
    probe("waited", when, TimGetTicks() - since > 100 ? "for a tap" : "no");
}

static void all(UInt16 library, const Char *when)
{
    UInt32 since;
    Err err;

    fresh(library);
    if (library)
        pictureLater("ExgConnect", 1000);
    ask(1500);
    since = TimGetTicks();
    ALERTS("ExgConnect", when, ExgConnect(&socket));
    after("ExgConnect", since);
    fresh(library);
    since = TimGetTicks();
    ALERTS("ExgGet", when, ExgGet(&socket));
    after("ExgGet", since);
    fresh(library);
    if (library)
        pictureLater("ExgAccept", 1000);
    ask(1500);
    since = TimGetTicks();
    ALERTS("ExgAccept", when, ExgAccept(&socket));
    after("ExgAccept", since);
    fresh(library);
    since = TimGetTicks();
    err = 99;
    ALERTS("ExgReceive", when, ExgReceive(&socket, buffer, 10, &err));
    number("ExgReceive's error", when, err);
    after("ExgReceive", since);
    fresh(library);
    since = TimGetTicks();
    err = 99;
    ALERTS("ExgSend", when, ExgSend(&socket, buffer, 10, &err));
    number("ExgSend's error", when, err);
    after("ExgSend", since);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    alertsOpen();
    all(0, "no library");
    all(2, "library 2");
    others();
    picture("end");
    alertsClose();
    probeEnd();
    return 0;
}
