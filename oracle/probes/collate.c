/*
 * How StrCompare and StrCaselessCompare order characters.
 *
 * `strings` found that StrCompare("abc", "ab") is 152 and
 * StrCompare("abc", "abd") is -4: the comparison is not of character codes.
 * This asks what it is of.
 *
 * * `value`, `caseless value`: every character from 1 to 255, alone,
 *   compared with the empty string: sixteen to a record, each four hex
 *   digits of the answer.
 * * `step`, `caseless step`: every character compared with the one before
 *   it in code, the same way: what the answer is where neither string
 *   ends.
 * * `pair`: whether the first difference decides, or a difference of
 *   letters outweighs an earlier difference of case.
 */

#include "probe.h"

static Char one[2];
static Char other[2];

static void hex4(Char *to, UInt16 value)
{
    static const Char digits[] = "0123456789ABCDEF";
    Int16 i;

    for (i = 0; i < 4; i++)
        to[i] = digits[(value >> (12 - 4 * i)) & 15];
}

/* 0 values; 1 caseless values; 2 steps; 3 caseless steps */
static void table(const Char *function, UInt16 which)
{
    UInt16 row, column;
    Char args[5];

    for (row = 0; row < 16; row++) {
        for (column = 0; column < 16; column++) {
            UInt16 code = row * 16 + column;
            Int16 answer = 0;

            one[0] = (Char)code;
            other[0] = (Char)(code - 1);
            if (code >= (which < 2 ? 1 : 2)) {
                switch (which) {
                case 0: answer = StrCompare(one, ""); break;
                case 1: answer = StrCaselessCompare(one, ""); break;
                case 2: answer = StrCompare(one, other); break;
                default: answer = StrCaselessCompare(one, other); break;
                }
            }
            hex4(probeResult + column * 4, (UInt16)answer);
        }
        probeResult[64] = 0;
        hex4(args, row << 12);
        args[1] = '0';
        args[2] = 0;
        probe(function, args, probeResult);
    }
}

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    table("value", 0);
    table("caseless value", 1);
    table("step", 2);
    table("caseless step", 3);

    probeNote("pair");
    number("pair", "a, A", StrCompare("a", "A"));
    number("pair", "A, a", StrCompare("A", "a"));
    number("pair", "Aa, ab", StrCompare("Aa", "ab"));
    number("pair", "ab, Aa", StrCompare("ab", "Aa"));
    number("pair", "aB, Ab", StrCompare("aB", "Ab"));
    number("pair", "Ab, aB", StrCompare("Ab", "aB"));
    number("pair", "Ab, ab", StrCompare("Ab", "ab"));
    number("pair", "abc, Ab", StrCompare("abc", "Ab"));
    number("pair", "Ab, abc", StrCompare("Ab", "abc"));
    number("pair", "ab, abc", StrCompare("ab", "abc"));
    number("pair", "caseless Aa, ab", StrCaselessCompare("Aa", "ab"));
    number("pair", "caseless a, A", StrCaselessCompare("a", "A"));
    number("pair", "caseless ab, abc", StrCaselessCompare("ab", "abc"));
    number("pair", "caseless abc, ab", StrCaselessCompare("abc", "ab"));
    number("pair", "n a, A, 1", StrNCompare("a", "A", 1));
    number("pair", "n Aa, ab, 2", StrNCompare("Aa", "ab", 2));
    number("pair", "n Aa, ab, 1", StrNCompare("Aa", "ab", 1));
    number("pair", "n abc, ab, 3", StrNCompare("abc", "ab", 3));
    number("pair", "n caseless abc, ab, 3", StrNCaselessCompare("abc", "ab", 3));

    probeEnd();
    return 0;
}
