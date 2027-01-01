/*
 * The Net library opened by a program with nothing set up, as tgtelnet and
 * DirectLink do: NetLibOpen's error, the interface's, and the open count;
 * again while it is open; NetLibClose, at once or not, and after it; the
 * ticks each takes, by eights; the screen by hash, for what the library itself shows;
 * hosts looked up, and a socket opened,
 * sent from, read from and connected with no interface up; and the PPP interface's baud set through an interface of no name.
 */

#include "probe.h"
#include <NetMgr.h>
#include "picture.h"

static UInt16 ref;

static void tell(const Char *function, const Char *args, UInt16 error, UInt16 second, UInt32 ticks)
{
    UInt16 count = 0xBEEF, error2;
    Char *p = probeResult;

    ticks = TimGetTicks() - ticks;
    error2 = NetLibOpenCount(ref, &count);
    p = probeNumber(p, error);
    *p++ = ' ';
    p = probeNumber(p, second);
    *p++ = ' ';
    p = probeNumber(p, error2);
    *p++ = ' ';
    probeNumber(p, count);
    probe(function, args, probeResult);
    probeNumber(probeResult, (ticks + 3) / 8);
    probe("ticks", args, probeResult);
}

static void odd(const Char *name)
{
    static NetHostInfoBufType buffer;
    Err error = 0xBEEF;
    NetHostInfoType *host;
    Char *p = probeResult;

    MemSet(&buffer, sizeof buffer, 0x5A);
    host = NetLibGetHostByName(ref, (Char *) name, &buffer, 300, &error);
    p = probeNumber(p, error);
    if (host) {
        *p++ = ' ';
        p = probeHex(p, host->addrListP[0], 4);
        *p++ = ' ';
        StrCopy(p, host->nameP);
    }
    probe("odd", name, probeResult);
}

static void odds(void)
{
    odd("12");
    odd("");
    odd("10.1");
    odd("10.1.2");
    odd("300.1.1.1");
    odd("1.2.3.4.");
    odd("1.2.3.4.5");
    odd(".1.2.3");
    odd("1..2.3");
    odd("1.2.3.4x");
    odd("010.0x10.1.2");
    odd("4294967295");
    odd("0.0.0.0");
    odd("255.255.255.255");
    odd(" 1.2.3.4");
    odd("localhost");
}

static void calls(const Char *args)
{
    static NetHostInfoBufType buffer;
    Err error = 0xBEEF;
    UInt32 from = TimGetTicks();
    NetHostInfoType *host = NetLibGetHostByName(ref, "palm.example", &buffer, 300, &error);

    tell("host", args, error, host != 0, from);
    error = 0xBEEF;
    from = TimGetTicks();
    MemSet(&buffer, sizeof buffer, 0x5A);
    host = NetLibGetHostByName(ref, "10.0.0.1", &buffer, 300, &error);
    tell("host by number", args, error, host != 0, from);
    if (host) {
        UInt8 *at = (UInt8 *) &buffer, **list = host->addrListP;
        Char **other = host->nameAliasesP;
        Char *p = probeResult;
        UInt16 i, used = 0;

        p = probeNumber(p, (UInt8 *) host - at);
        *p++ = ' ';
        p = probeNumber(p, (UInt8 *) host->nameP - at);
        *p++ = ' ';
        StrCopy(p, host->nameP);
        p += StrLen(p);
        *p++ = ' ';
        p = probeNumber(p, (UInt8 *) other - at);
        *p++ = ' ';
        p = probeNumber(p, other[0] != 0);
        *p++ = ' ';
        p = probeNumber(p, host->addrType);
        *p++ = ' ';
        p = probeNumber(p, host->addrLen);
        *p++ = ' ';
        p = probeNumber(p, (UInt8 *) list - at);
        *p++ = ' ';
        p = probeNumber(p, list[0] - at);
        *p++ = ' ';
        p = probeHex(p, list[0], 4);
        *p++ = ' ';
        probeNumber(p, list[1] != 0);
        probe("host told", args, probeResult);
        /* Where it is written to, each run of bytes from and to. */
        p = probeResult;
        for (i = 0; i <= sizeof buffer; i++) {
            Boolean here = i < sizeof buffer && at[i] != 0x5A;

            if (here != used) {
                p = probeNumber(p, i);
                *p++ = here ? '-' : ' ';
            }
            used = here;
        }
        *p = 0;
        probe("host bytes", args, probeResult);
    }
}

static void open(const Char *args)
{
    UInt16 face = 0xBEEF, error, second;
    UInt32 from = TimGetTicks();

    error = NetLibOpen(ref, &face);
    tell("open", args, error, face, from);
    picture(args);
    calls(args);
    error = 0xBEEF;
    from = TimGetTicks();
    face = NetLibSocketOpen(ref, netSocketAddrINET, netSocketTypeStream, 0, 100, &error);
    tell("socket", args, error, face, from);
    if (face != 0xFFFF) {
        NetSocketAddrINType to;
        Char out[4] = "hi";

        MemSet(&to, sizeof to, 0);
        to.family = netSocketAddrINET;
        to.port = 23;
        to.addr = 0x0A000001;
        error = 0xBEEF;
        from = TimGetTicks();
        second = NetLibSend(ref, face, out, 2, 0, 0, 0, 100, &error);
        tell("send", args, error, second, from);
        error = 0xBEEF;
        from = TimGetTicks();
        second = NetLibReceive(ref, face, out, 2, 0, 0, 0, 100, &error);
        tell("receive", args, error, second, from);
        error = 0xBEEF;
        from = TimGetTicks();
        second = NetLibSocketConnect(ref, face, (NetSocketAddrType *) &to, sizeof to, 100, &error);
        tell("connect", args, error, second, from);
        from = TimGetTicks();
        face = NetLibSocketClose(ref, face, 100, &error);
        tell("socket closed", args, error, face, from);
    }
}

static void close(const Char *args, UInt16 now)
{
    UInt32 from = TimGetTicks();

    tell("close", args, NetLibClose(ref, now), 0, from);
}

static void face(const Char *args, UInt32 creator, UInt16 which, UInt16 length)
{
    UInt32 value = 57600;

    probeNumber(probeResult, NetLibIFSettingSet(ref, creator, 0, which, &value, length));
    probe("face", args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    Err error = 0xBEEF;
    Int16 socket;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    SysLibFind("Net.lib", &ref);
    face("none 1C", 0, 0x1C, 4);
    face("none 1C short", 0, 0x1C, 2);
    face("ppp 1C", 'ppp_', 0x1C, 4);
    face("other 1C", 'zzzz', 0x1C, 4);
    face("none 1D", 0, 0x1D, 4);
    face("none 1C 1", 0, 0x1C, 1);
    face("none 1C 32", 0, 0x1C, 32);
    face("none 12", 0, 0x12, 4);
    face("none 11", 0, 0x11, 2);
    face("none 0D", 0, 0x0D, 2);
    face("loop 1C", 'loop', 0x1C, 4);
    face("none 17", 0, 0x17, 4);
    face("none 17 short", 0, 0x17, 2);
    calls("closed library");
    socket = NetLibSocketOpen(ref, netSocketAddrINET, netSocketTypeStream, 0, 100, &error);
    probeNumber(probeResult, error);
    probe("socket", "closed library", probeResult);
    probeNumber(probeResult, socket);
    probe("socket", "its number", probeResult);
    close("never open", 0);
    open("first");
    odds();
    open("second");
    close("once", 0);
    close("twice", 1);
    close("thrice", 1);
    open("again");
    close("at once", 1);
    open("for a wait");
    close("with a wait", 0);
    probeNumber(probeResult, NetLibOpenIfCloseWait(ref));
    probe("wait", "opened again", probeResult);
    close("again with a wait", 0);
    SysTaskDelay(150);
    tell("count", "later", 0, 0, TimGetTicks());
    open("after a wait");
    close("the last", 1);
    probeNumber(probeResult, NetLibOpenIfCloseWait(ref));
    probe("wait", "closed", probeResult);
    probeEnd();
    return 0;
}
