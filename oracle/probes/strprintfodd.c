/*
 * StrVPrintF given what Palm OS does not list: precisions, the # flag,
 * letters that are no conversion, a % at the end, %lc. On the retail ROM
 * only: the debug ROM stops at the first with a fatal error. The arguments are laid out here byte by byte, as
 * a caller's stack holds them, and passed to StrVPrintF as its va_list,
 * so their sizes are the probe's to say: a word for %d, %u, %x and %c, a
 * long for %ld, %lu, %lx, and a pointer for %s.
 */

#include "probe.h"

static UInt8 args[32];
static Int16 used;
static Char out[128];

static void word(UInt16 v)
{
    args[used++] = (UInt8)(v >> 8);
    args[used++] = (UInt8)v;
}

static void longword(UInt32 v)
{
    word((UInt16)(v >> 16));
    word((UInt16)v);
}

static void ptr(const void *p)
{
    longword((UInt32)p);
}

static void made(const Char *format)
{
    Int16 n;
    Char *p;

    MemSet(out, sizeof(out), '#');
    n = StrVPrintF(out, format, (_Palm_va_list)args);
    p = probeNumber(probeResult, n);
    *p++ = ' ';
    *p++ = '[';
    StrCopy(p, out);
    p += StrLen(p);
    *p++ = ']';
    *p = 0;
    probe("StrVPrintF", format, probeResult);
    used = 0;
}

static Char hello[] = "hello";

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    word(10); made("%o");
    ptr(hello); made("%.3s");
    word(42); made("%.4d");
    word(42); made("%#x");
    word(42); made("%q");
    word(42); made("%");
    word(42); made("ends %");
    word(42); made("%z|");
    word(42); made("a%qb%dc");
    word(5); word(42); made("%5.2d|");
    longword(0x41424344UL); made("a%lcb");
    longword(42); made("%lc");
    longword(0x41424344UL); made("a%lqb");
    probeEnd();
    return 0;
}
