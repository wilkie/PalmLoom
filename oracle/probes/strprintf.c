/*
 * StrPrintF and StrVPrintF: the text made and the length answered, for
 * each conversion, its flags, widths and precisions, and for conversions
 * Palm OS does not list. The arguments are laid out here byte by byte, as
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
static Char empty[] = "";

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    Int16 n;
    Char *p;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    made("plain");
    made("%%");
    word(5); made("%d");
    word((UInt16)-5); made("%d");
    word(32767); made("%d");
    word(0x8000); made("%d");
    word(0); made("%d");
    word(0xFFFF); made("%u");
    word(0x8000); made("%u");
    word(0xFFFF); made("%i");
    word(0xBEEF); made("%x");
    word(0xBEEF); made("%X");
    word(0xAB); made("%x");
    word(0x7FFF); made("%x");
    word(0); made("%x");
    longword(123456789); made("%ld");
    longword((UInt32)-123456789L); made("%ld");
    longword(0xFFFFFFFFUL); made("%lu");
    longword(0x80000000UL); made("%lu");
    longword(0xDEADBEEFUL); made("%lx");
    longword(0xDEADBEEFUL); made("%lX");
    longword(0xABUL); made("%lx");
    longword(0x12345678UL); made("%li");
    word(42); made("%hd");
    word('A'); made("%c");
    word('A'); made("[%c]");
    word(0x1241); made("%c");
    ptr(hello); made("%s");
    ptr(empty); made("%s!");
    ptr(hello); made("%8s|");
    ptr(hello); made("%-8s|");
    ptr(hello); made("%3s|");
    word(42); made("%5d|");
    word(42); made("%-5d|");
    word(42); made("%05d|");
    word((UInt16)-42); made("%05d|");
    word((UInt16)-42); made("%5d|");
    word((UInt16)-42); made("%-5d|");
    word(42); made("%-05d|");
    word(42); made("%+d");
    word((UInt16)-42); made("%+d");
    word(42); made("%+5d|");
    word(42); made("% d");
    word(42); made("% 5d|");
    word(42); made("%2d");
    word(12345); made("%2d");
    word(0xAB); made("%04x");
    word(0xAB); made("%10x|");
    word(0xAB); made("%-10x|");
    word(0xAB); made("%010x|");
    longword(0xABUL); made("%04lx");
    longword(42); made("%8ld|");
    longword(42); made("%08ld|");
    word(5); word(42); made("%*d|");
    word(5); ptr(hello); made("%*s|");
    word(7); word(8); made("%d and %d");
    ptr(hello); word(3); made("%s=%d");
    word(65); made("%5c|");
    ptr(hello); longword(9); made("%s %lu");
    word(42); made("%12d|");
    longword(1234567890UL); made("%15ld|");

    MemSet(out, sizeof(out), '#');
    n = StrPrintF(out, "%s:%ld", hello, (Int32)77);
    p = probeNumber(probeResult, n);
    *p++ = ' ';
    StrCopy(p, out);
    probe("StrPrintF", "%s:%ld", probeResult);
    probeEnd();
    return 0;
}
