/*
 * The String Manager, at its edges: lengths, copies, comparisons, searches,
 * and numbers to text and back.
 *
 * Each record is one call. A comparison's answer is recorded as its sign,
 * `-1`, `0` or `1`: the documentation promises no more than the sign, and
 * what the number is beyond that is recorded apart, under `magnitude`,
 * where an implementation may be found to differ without being wrong.
 *
 * * `len`: empty, ordinary, and with a character above 127.
 * * `copy`, `ncopy`: StrNCopy short of, at and past the source's length;
 *   whether it ends what it copied (it is filled with `#` first).
 * * `cat`, `ncat`: StrNCat's count is of the whole destination, not of
 *   what is added.
 * * `compare`, `caseless`: order, case, a prefix, and characters above 127.
 * * `ncompare`, `ncaseless`: stopping at the count.
 * * `chr`, `str`: found, not found, the terminator, the empty string.
 * * `itoa`, `itoh`, `atoi`: zero, negative, the largest and smallest, signs
 *   and spaces and what follows the digits.
 * * `lower`: StrToLower.
 */

#include "probe.h"

static Char buffer[64];

static void fill(void)
{
    UInt16 i;

    for (i = 0; i < 20; i++)
        buffer[i] = '#';
    buffer[20] = 0;
}

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static Int32 sign(Int32 value)
{
    return value < 0 ? -1 : value > 0;
}

/* Where a search found something: its index, or -1. */
static Int32 where(const Char *in, const Char *found)
{
    return found ? (Int32)(found - in) : -1;
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const Char high[] = {'a', (Char)0xE9, 'b', 0};
    static const Char abc[] = "abcabc";

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    probeNote("len");
    number("len", "empty", StrLen(""));
    number("len", "hello", StrLen("hello"));
    number("len", "with a high character", StrLen(high));

    probeNote("copy");
    fill();
    StrCopy(buffer, "hello");
    probe("copy", "hello", buffer);
    fill();
    StrCopy(buffer, "");
    probe("copy", "empty", buffer);
    number("copy", "answers its destination", StrCopy(buffer, "x") == buffer);

    probeNote("ncopy");
    fill();
    StrNCopy(buffer, "hello", 3);
    probe("ncopy", "hello, 3", buffer);
    fill();
    StrNCopy(buffer, "hello", 5);
    probe("ncopy", "hello, 5", buffer);
    fill();
    StrNCopy(buffer, "hello", 6);
    probe("ncopy", "hello, 6", buffer);
    fill();
    StrNCopy(buffer, "hello", 9);
    buffer[12] = 0;
    probeHex(probeResult, (const UInt8 *)buffer, 12);
    probe("ncopy", "hello, 9, the bytes", probeResult);
    fill();
    StrNCopy(buffer, "hello", 0);
    probe("ncopy", "hello, 0", buffer);

    probeNote("cat");
    StrCopy(buffer, "ab");
    StrCat(buffer, "cd");
    probe("cat", "ab, cd", buffer);
    StrCopy(buffer, "ab");
    StrCat(buffer, "");
    probe("cat", "ab, empty", buffer);

    probeNote("ncat");
    StrCopy(buffer, "ab");
    StrNCat(buffer, "cdef", 5);
    probe("ncat", "ab, cdef, 5", buffer);
    StrCopy(buffer, "ab");
    StrNCat(buffer, "cdef", 7);
    probe("ncat", "ab, cdef, 7", buffer);
    StrCopy(buffer, "ab");
    StrNCat(buffer, "cdef", 3);
    probe("ncat", "ab, cdef, 3", buffer);
    StrCopy(buffer, "ab");
    StrNCat(buffer, "cdef", 2);
    probe("ncat", "ab, cdef, 2", buffer);

    probeNote("compare");
    number("compare", "abc, abc", sign(StrCompare("abc", "abc")));
    number("compare", "abc, abd", sign(StrCompare("abc", "abd")));
    number("compare", "abd, abc", sign(StrCompare("abd", "abc")));
    number("compare", "abc, ab", sign(StrCompare("abc", "ab")));
    number("compare", "ab, abc", sign(StrCompare("ab", "abc")));
    number("compare", "empty, empty", sign(StrCompare("", "")));
    number("compare", "empty, a", sign(StrCompare("", "a")));
    number("compare", "abc, ABC", sign(StrCompare("abc", "ABC")));
    number("compare", "a, B", sign(StrCompare("a", "B")));
    number("compare", "B, a", sign(StrCompare("B", "a")));
    number("compare", "high, abb", sign(StrCompare(high, "abb")));
    number("compare", "high, azb", sign(StrCompare(high, "azb")));

    probeNote("caseless");
    number("caseless", "abc, ABC", sign(StrCaselessCompare("abc", "ABC")));
    number("caseless", "abc, ABD", sign(StrCaselessCompare("abc", "ABD")));
    number("caseless", "ABD, abc", sign(StrCaselessCompare("ABD", "abc")));
    number("caseless", "a, B", sign(StrCaselessCompare("a", "B")));
    number("caseless", "abc, ab", sign(StrCaselessCompare("abc", "ab")));
    number("caseless", "high, aeb", sign(StrCaselessCompare(high, "aeb")));

    probeNote("ncompare");
    number("ncompare", "abcd, abxx, 2", sign(StrNCompare("abcd", "abxx", 2)));
    number("ncompare", "abcd, abxx, 3", sign(StrNCompare("abcd", "abxx", 3)));
    number("ncompare", "abc, abc, 9", sign(StrNCompare("abc", "abc", 9)));
    number("ncompare", "abc, xyz, 0", sign(StrNCompare("abc", "xyz", 0)));
    number("ncaseless", "ABcd, abXX, 2", sign(StrNCaselessCompare("ABcd", "abXX", 2)));
    number("ncaseless", "ABcd, abXX, 3", sign(StrNCaselessCompare("ABcd", "abXX", 3)));

    probeNote("magnitude");
    number("magnitude", "compare abc, abd", StrCompare("abc", "abd"));
    number("magnitude", "compare abc, ab", StrCompare("abc", "ab"));
    number("magnitude", "compare a, z", StrCompare("a", "z"));
    number("magnitude", "caseless abc, ABD", StrCaselessCompare("abc", "ABD"));

    probeNote("chr");
    number("chr", "abcabc, b", where(abc, StrChr(abc, 'b')));
    number("chr", "abcabc, z", where(abc, StrChr(abc, 'z')));
    number("chr", "abcabc, the terminator", where(abc, StrChr(abc, 0)));

    probeNote("str");
    number("str", "abcabc, ca", where(abc, StrStr(abc, "ca")));
    number("str", "abcabc, abc", where(abc, StrStr(abc, "abc")));
    number("str", "abcabc, cb", where(abc, StrStr(abc, "cb")));
    number("str", "abcabc, empty", where(abc, StrStr(abc, "")));
    number("str", "abcabc, abcabcabc", where(abc, StrStr(abc, "abcabcabc")));

    probeNote("itoa");
    probe("itoa", "0", StrIToA(buffer, 0));
    probe("itoa", "42", StrIToA(buffer, 42));
    probe("itoa", "-42", StrIToA(buffer, -42));
    probe("itoa", "2147483647", StrIToA(buffer, 2147483647L));
    probe("itoa", "-2147483648", StrIToA(buffer, (Int32)0x80000000L));
    number("itoa", "answers its destination", StrIToA(buffer, 7) == buffer);

    probeNote("itoh");
    probe("itoh", "0", StrIToH(buffer, 0));
    probe("itoh", "255", StrIToH(buffer, 255));
    probe("itoh", "0xDEADBEEF", StrIToH(buffer, 0xDEADBEEFUL));

    probeNote("atoi");
    number("atoi", "0", StrAToI("0"));
    number("atoi", "42", StrAToI("42"));
    number("atoi", "-42", StrAToI("-42"));
    number("atoi", "+42", StrAToI("+42"));
    number("atoi", "space 42", StrAToI(" 42"));
    number("atoi", "42abc", StrAToI("42abc"));
    number("atoi", "abc", StrAToI("abc"));
    number("atoi", "empty", StrAToI(""));
    number("atoi", "007", StrAToI("007"));
    number("atoi", "2147483647", StrAToI("2147483647"));
    number("atoi", "2147483648", StrAToI("2147483648"));
    number("atoi", "-2147483648", StrAToI("-2147483648"));

    probeNote("lower");
    probe("lower", "Hello, World 42", StrToLower(buffer, "Hello, World 42"));
    probeHex(probeResult, (const UInt8 *)StrToLower(buffer, "\xC9\xD6Z"), 3);
    probe("lower", "C9 D6 5A, the bytes", probeResult);

    probeEnd();
    return 0;
}
