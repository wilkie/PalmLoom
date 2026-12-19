/*
 * Beaming on a Palm III with no infrared hardware: ExgPut of a socket of
 * a name, a description and Memo Pad's creator, the host tapping OK on
 * the alert it shows, pictured first; what it answers and the socket
 * after; then ExgDisconnect with its error, as a program does with no
 * ExgSend after a failed ExgPut (the debug ROM's IrLib.c stops for
 * that), which asks whether to turn receiving on, the host tapping No,
 * pictured first; and what it answers.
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
    number("size", "socket", sizeof socket);

    probeNote("put");
    pictureLater("alert", 1500);
    ask(20, 150, 2500);
    pictureLater("receive", 4000);
    ask(66, 146, 4500);
    err = ExgPut(&socket);
    number("put", "", err);
    bytesOf("after", &socket);
    picture("after");
    number("disconnect", "", ExgDisconnect(&socket, err));
    picture("end");
    bytesOf("end", &socket);

    probeEnd();
    return 0;
}
