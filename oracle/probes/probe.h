/*
 * Shared machinery for oracle probes.
 *
 * BUILT, AND NOT YET RUN. Written from Palm OS's documentation; it compiles
 * with the toolchain (oracle/README.md, "The toolchain"), and its first run
 * on a ROM is its first test.
 *
 * A probe is a real Palm application that calls part of the OS with known
 * inputs and writes down what came back. The same binary runs twice: once on
 * a real ROM, under an emulator of the hardware, to record the answers, and
 * once under PalmLoom to see whether we agree. Nothing here is clever, on
 * purpose -- the probe must not be a plausible place for a discrepancy to
 * originate.
 *
 * Output is one record per line, exactly as the other Looms' probes write
 * it:
 *
 *     function <TAB> arguments <TAB> result <LF>
 *
 * The records leave through the DragonBall's UART: each byte is written to
 * the transmit register by the probe itself, not through the Serial Manager,
 * so that nothing of the OS under test is between the probe and whoever is
 * listening. The recorder taps writes to that address; PalmLoom's own
 * register takes them. If the OS is broken the records still arrive, and a
 * crash leaves every record before it.
 *
 * To measure before this is relied on: that writing the register with the
 * UART off disturbs nothing, and that the register is where PROBE_UTX says
 * on each processor.
 */

#ifndef PROBE_H
#define PROBE_H

#include <PalmOS.h>

/* The low byte of the UART's transmit register (UTX), as the MC68328's and
 * the MC68EZ328's manuals place it. */
#define PROBE_UTX ((volatile UInt8 *)0xFFFFF907L)

/* A probe uses what it needs of this; the rest is not a mistake. */
#define PROBE_UNUSED __attribute__((unused))

/* Scratch space for building the two variable fields of a record. The
 * result is in the probe's heap (probeOpen): a drawing's bitmap in hex
 * outgrows what a probe's globals should hold. */
static Char probeArgs[256] PROBE_UNUSED;
#define PROBE_RESULT 16384L
static Char *probeResult = 0;

static void probeByte(UInt8 byte)
{
    *PROBE_UTX = byte;
}

/* One field, with the four characters that would break a record escaped. */
static void probeField(const Char *text)
{
    for (; *text; text++) {
        switch (*text) {
        case '\\':
            probeByte('\\');
            probeByte('\\');
            break;
        case '\t':
            probeByte('\\');
            probeByte('t');
            break;
        case '\r':
            probeByte('\\');
            probeByte('r');
            break;
        case '\n':
            probeByte('\\');
            probeByte('n');
            break;
        default:
            probeByte((UInt8)*text);
        }
    }
}

/* One record. */
static void probe(const Char *function, const Char *args, const Char *result)
{
    probeField(function);
    probeByte('\t');
    probeField(args);
    probeByte('\t');
    probeField(result);
    probeByte('\n');
}

/* A note: the records after it are of this section. */
PROBE_UNUSED static void probeNote(const Char *text)
{
    probe("#", "", text);
}

/* A number in decimal, with no library behind it: one less thing between
 * the probe and what it measures. Answers where the text ends. */
PROBE_UNUSED static Char *probeNumber(Char *out, Int32 value)
{
    Char digits[12];
    Int16 count = 0;
    UInt32 rest = value < 0 ? (UInt32)0 - (UInt32)value : (UInt32)value;

    if (value < 0)
        *out++ = '-';
    do {
        digits[count++] = (Char)('0' + rest % 10);
        rest /= 10;
    } while (rest);
    while (count)
        *out++ = digits[--count];
    *out = 0;
    return out;
}

/* `count` bytes in hex, two digits each. Answers where the text ends. */
PROBE_UNUSED static Char *probeHex(Char *out, const UInt8 *bytes, UInt16 count)
{
    static const Char digits[] = "0123456789ABCDEF";

    while (count--) {
        *out++ = digits[*bytes >> 4];
        *out++ = digits[*bytes++ & 15];
    }
    *out = 0;
    return out;
}

/* Starts a run. MemPtrNew is load-bearing: where it fails the probe says
 * nothing at all, and silence is unmistakable. */
static Boolean probeOpen(void)
{
    probeResult = (Char *)MemPtrNew(PROBE_RESULT);
    return probeResult != 0;
}

/* Ends a run: the marker the recorder stops at, and then nothing. A probe
 * never returns to the Launcher, which would start drawing over what the
 * probe left on the screen. */
static void probeEnd(void)
{
    probe("#end", "", "ok");
    for (;;)
        ;
}

#endif
