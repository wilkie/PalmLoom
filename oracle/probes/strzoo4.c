/*
 * 300 calls of the String Manager, of the Font Manager's measuring of text
 * and of the dates' and times' routines, their arguments made in a
 * pseudo-random order, seed 4. Each record is the call's number, what it
 * answered (of a comparison, its sign) and the text it left, in hex.
 */

#include "probe.h"

static Char out[256];
static const Char *kept;
static Int32 n;

static Int32 sign(Int16 value)
{
    return value < 0 ? -1 : value > 0;
}

#define where(text, found) (kept = (text), place(found))

static Int32 place(const Char *found)
{
    return found ? found - kept : -1;
}

static __attribute__((unused)) Int32 adjusted(Int16 year, Int16 month, Int16 day, Int32 by)
{
    DateType date;

    date.year = year - 1904;
    date.month = month;
    date.day = day;
    DateAdjust(&date, by);
    return *(UInt16 *)&date;
}

static __attribute__((unused)) Int32 days(Int16 year, Int16 month, Int16 day)
{
    DateType date;

    date.year = year - 1904;
    date.month = month;
    date.day = day;
    return DateToDays(date);
}

static __attribute__((unused)) void dated(UInt32 seconds, Int32 by)
{
    DateTimeType when;

    TimSecondsToDateTime(seconds, &when);
    probeHex(out, (UInt8 *)&when, sizeof when);
    TimAdjust(&when, by);
    probeHex(out + StrLen(out), (UInt8 *)&when, sizeof when);
    n = TimDateTimeToSeconds(&when);
}

static __attribute__((unused)) void fits(const Char *text, Int16 width, Int16 length)
{
    Boolean within = false;

    FntCharsInWidth(text, &width, &length, &within);
    StrPrintF(out, "%d %d %d", width, length, (Int16)within);
}

static void told(const Char *function, Int16 number)
{
    Char args[8];
    Char *p = probeNumber(probeResult, n);

    *p++ = ' ';
    out[100] = 0;
    probeHex(p, (UInt8 *)out, StrLen(out));
    StrIToA(args, number);
    probe(function, args, probeResult);
    MemSet(out, sizeof out, 0);
    n = 0;
}

static void part0(void)
{
    n = sign(StrNCaselessCompare("Quick \311T\311 ", "Quick -T\311 ", 0));
    told("StrNCaselessCompare", 0);
    n = sign(StrNCaselessCompare("x -7 fox, BROWN\011", "x -7 fox, BROWN\011", 3));
    told("StrNCaselessCompare", 1);
    n = sign(StrCaselessCompare("-7, supercalifragilistic, ", "-7, supercalifragil"));
    told("StrCaselessCompare", 2);
    n = StrAToI("8x");
    told("StrAToI", 3);
    StrToLower(out, "lazy-dog na\357ve fox, ");
    told("StrToLower", 4);
    FntSetFont((FontID)0); n = FntLineWidth("", 0);
    told("FntLineWidth", 5);
    n = days(1954, 3, 22);
    told("DateToDays", 6);
    n = DayOfMonth(12, 8, 1975);
    told("DayOfMonth", 7);
    n = sign(StrNCaselessCompare("", "", 2));
    told("StrNCaselessCompare", 8);
    n = where("the caf\351\011Quick\011", StrChr(kept, 32));
    told("StrChr", 9);
    n = StrPrintF(out, "a % 04Ld,%-8d,%+s,%*d", 2147483647L, (Int16)5286, "", (Int16)11, (Int16)0);
    told("StrPrintF", 10);
    n = DaysInMonth(8, 2029);
    told("DaysInMonth", 11);
    StrCopy(out, ""); StrNCat(out, "it's  ", 35);
    told("StrNCat", 12);
    StrNCopy(out, "the ", 17);
    told("StrNCopy", 13);
    n = sign(StrNCaselessCompare("fox 12 supercalifragilistic\012BROWN ", "fox 12 supercalifragilistic\012BROWN ", 10));
    told("StrNCaselessCompare", 14);
    n = DayOfWeek(11, 11, 2011);
    told("DayOfWeek", 15);
    n = StrAToI("841 5");
    told("StrAToI", 16);
    dated(0xDEBD8E9BUL, -4387498L);
    told("TimSecondsToDateTime", 17);
    n = adjusted(1907, 4, 6, 30L);
    told("DateAdjust", 18);
    StrIToH(out, 0L);
    told("StrIToH", 19);
    StrCopy(out, "1.2.3"); StrLocalizeNumber(out, 32, 44);
    told("StrLocalizeNumber", 20);
    FntSetFont((FontID)0); fits("the ", 76, 4);
    told("FntCharsInWidth", 21);
    StrIToA(out, 0L);
    told("StrIToA", 22);
    StrIToH(out, 0L);
    told("StrIToH", 23);
    n = StrPrintF(out, "% -X", (Int16)22);
    told("StrPrintF", 24);
    n = sign(StrCaselessCompare("supercalifragilistic fox ", "supercalif agilistic fox "));
    told("StrCaselessCompare", 25);
    n = StrPrintF(out, "a % hi % -8Lx", (Int16)39, 355L);
    told("StrPrintF", 26);
    TimeToAscii(5, 18, (TimeFormatType)5, out);
    told("TimeToAscii", 27);
    n = sign(StrNCompare("o\011it's supercalifragilistic Quick\011", "o\011it's supe califragilistic Quick\011", 9));
    told("StrNCompare", 28);
    n = StrPrintF(out, "%03hd,%+ 04hu,%-*Li,%-+07X", (Int16)76, (Int16)0, (Int16)-4, 2147483647L, (Int16)54);
    told("StrPrintF", 29);
}

static void part1(void)
{
    StrNCopy(out, "it's  ", 39);
    told("StrNCopy", 30);
    FntSetFont((FontID)1); fits("", 61, 0);
    told("FntCharsInWidth", 31);
    n = StrPrintF(out, "% -04ld %03hx % -03ld", -1795537210L, (Int16)43, 0L);
    told("StrPrintF", 32);
    n = where("\311T\311  it's supercalifragilistic  caf\351 ", StrStr(kept, "the"));
    told("StrStr", 33);
    dated(0x4DD2C995UL, 0L);
    told("TimSecondsToDateTime", 34);
    n = sign(StrCaselessCompare("", ""));
    told("StrCaselessCompare", 35);
    n = StrPrintF(out, "%% %12c%+8c%5i%9d", 55, 115, (Int16)-40, (Int16)0);
    told("StrPrintF", 36);
    FntSetFont((FontID)0); n = FntCharsWidth("the\011", 4);
    told("FntCharsWidth", 37);
    n = sign(StrCompare("-7 \337, supercalifragilistic o\012o ", "a7 \337, sup"));
    told("StrCompare", 38);
    n = sign(StrNCompare("12 \306on, ", "12 \306on, ", 10));
    told("StrNCompare", 39);
    TimeToAscii(16, 19, (TimeFormatType)8, out);
    told("TimeToAscii", 40);
    FntSetFont((FontID)1); n = FntCharsWidth("\306on  1,234.5 ", 0);
    told("FntCharsWidth", 41);
    StrNCopy(out, "\214  -7\011\306on, ", 27);
    told("StrNCopy", 42);
    n = StrAToI("-484999517x");
    told("StrAToI", 43);
    TimeToAscii(22, 13, (TimeFormatType)4, out);
    told("TimeToAscii", 44);
    dated(0xC3AAF138UL, -6174064L);
    told("TimSecondsToDateTime", 45);
    n = StrAToI(" 300973538x");
    told("StrAToI", 46);
    StrCopy(out, ".5"); StrLocalizeNumber(out, 44, 46);
    told("StrLocalizeNumber", 47);
    n = where("lazy-dog BROWN\011\306on\011it's ", StrChr(kept, 120));
    told("StrChr", 48);
    dated(0x530D03EEUL, 1010575L);
    told("TimSecondsToDateTime", 49);
    FntSetFont((FontID)0); fits("supercalifragilistic A.B fox \306on\011", 67, 33);
    told("FntCharsInWidth", 50);
    FntSetFont((FontID)2); n = FntCharsWidth("it's\012\337\012supercalifragilistic  o\012\311T\311 ", 25);
    told("FntCharsWidth", 51);
    n = StrPrintF(out, "%-5u %04c", (Int16)-2, 101);
    told("StrPrintF", 52);
    n = StrPrintF(out, "%% %-8x%-06s", (Int16)-65, "the, ");
    told("StrPrintF", 53);
    StrToLower(out, "BROWN ");
    told("StrToLower", 54);
    TimeToAscii(7, 38, (TimeFormatType)5, out);
    told("TimeToAscii", 55);
    TimeToAscii(23, 42, (TimeFormatType)0, out);
    told("TimeToAscii", 56);
    StrIToH(out, 3L);
    told("StrIToH", 57);
    StrCopy(out, "-5"); StrDelocalizeNumber(out, 44, 46);
    told("StrDelocalizeNumber", 58);
    n = sign(StrCompare("x  supercalifragilistic  ", "x  supercalifragilis"));
    told("StrCompare", 59);
}

static void part2(void)
{
    TimeToAscii(17, 45, (TimeFormatType)2, out);
    told("TimeToAscii", 60);
    TimeToAscii(17, 52, (TimeFormatType)5, out);
    told("TimeToAscii", 61);
    n = StrPrintF(out, "a % 09s %-Ld", "\214 ", -1803711767L);
    told("StrPrintF", 62);
    dated(0xB718B36DUL, 0L);
    told("TimSecondsToDateTime", 63);
    n = StrPrintF(out, "% -c %lX % -06X", 99, 2147483647L, (Int16)-23541);
    told("StrPrintF", 64);
    FntSetFont((FontID)2); fits("x na\357ve\012", 39, 8);
    told("FntCharsInWidth", 65);
    StrCopy(out, "no, no."); StrLocalizeNumber(out, 46, 44);
    told("StrLocalizeNumber", 66);
    n = DayOfWeek(10, 23, 2019);
    told("DayOfWeek", 67);
    n = sign(StrCaselessCompare("A.B\011supercalifragilistic ", "A.B\011supercalifragil s"));
    told("StrCaselessCompare", 68);
    n = sign(StrCaselessCompare("Quick 12\011", "Q"));
    told("StrCaselessCompare", 69);
    n = where("", StrChr(kept, 0));
    told("StrChr", 70);
    n = StrPrintF(out, "%6c", 82);
    told("StrPrintF", 71);
    StrCopy(out, "the 12 "); StrNCat(out, "na\357ve  \337 caf\351  the fox  ", 30);
    told("StrNCat", 72);
    StrCopy(out, "no, no."); StrLocalizeNumber(out, 44, 46);
    told("StrLocalizeNumber", 73);
    DateToAscii(7, 18, 1927, (DateFormatType)6, out);
    told("DateToAscii", 74);
    StrCopy(out, "\306on, "); StrNCat(out, "\337 \306on Quick ", 23);
    told("StrNCat", 75);
    StrToLower(out, "\311T\311, -7  ");
    told("StrToLower", 76);
    FntSetFont((FontID)2); n = FntWordWrap("", 96);
    told("FntWordWrap", 77);
    StrCopy(out, "no, no."); StrLocalizeNumber(out, 39, 46);
    told("StrLocalizeNumber", 78);
    FntSetFont((FontID)7); n = FntCharsWidth("supercalifragilistic\012x ", 3);
    told("FntCharsWidth", 79);
    n = StrAToI(" 6.9");
    told("StrAToI", 80);
    StrCopy(out, "na\357ve\011"); StrNCat(out, "x it's, \337\011", 22);
    told("StrNCat", 81);
    FntSetFont((FontID)7); n = FntWordWrap("fox caf\351 ", 34);
    told("FntWordWrap", 82);
    StrNCopy(out, "\306on, caf\351, \337 ", 28);
    told("StrNCopy", 83);
    n = where("lazy-dog fox  it's\011fox, ", StrStr(kept, "BR"));
    told("StrStr", 84);
    n = where("the, ", StrChr(kept, 120));
    told("StrChr", 85);
    FntSetFont((FontID)1); fits("BROWN, o  ", 70, 10);
    told("FntCharsInWidth", 86);
    FntSetFont((FontID)0); n = FntLineWidth("", 0);
    told("FntLineWidth", 87);
    n = StrPrintF(out, "%% %+1c %-+x", 77, (Int16)-86);
    told("StrPrintF", 88);
    FntSetFont((FontID)0); fits("Quick\0111,234.5  the ", 21, 19);
    told("FntCharsInWidth", 89);
}

static void part3(void)
{
    n = sign(StrCompare("\214\011na\357ve 1,234.5 \337 \311T\311 ", "\214\011na\357ve 1,234.- \337 \311T\311 "));
    told("StrCompare", 90);
    StrCopy(out, ".5"); StrLocalizeNumber(out, 32, 44);
    told("StrLocalizeNumber", 91);
    DateToAscii(5, 13, 1989, (DateFormatType)11, out);
    told("DateToAscii", 92);
    n = sign(StrCaselessCompare("\306on  \214\011A.B\0121,234.5 ", "\306on  \214-A.B\0121,234.5 "));
    told("StrCaselessCompare", 93);
    StrCopy(out, "1.234,56"); StrDelocalizeNumber(out, 46, 44);
    told("StrDelocalizeNumber", 94);
    n = StrPrintF(out, "%-*hi", (Int16)6, (Int16)-7819);
    told("StrPrintF", 95);
    n = StrAToI(" 4 5");
    told("StrAToI", 96);
    FntSetFont((FontID)7); n = FntCharsWidth("", 0);
    told("FntCharsWidth", 97);
    n = where("BROWN\011", StrStr(kept, "the"));
    told("StrStr", 98);
    FntSetFont((FontID)0); n = FntWordWrap("\214  \214\011\337  ", 68);
    told("FntWordWrap", 99);
    StrIToA(out, -346L);
    told("StrIToA", 100);
    StrIToH(out, 2147483647L);
    told("StrIToH", 101);
    n = StrPrintF(out, "a %-7u", (Int16)12);
    told("StrPrintF", 102);
    n = StrPrintF(out, "%% %-06c% -*hx%5lu%+ 11c", 51, (Int16)-3, (Int16)0, 3L, 102);
    told("StrPrintF", 103);
    StrCopy(out, "12  "); StrNCat(out, "supercalifragilistic, ", 19);
    told("StrNCat", 104);
    n = StrAToI("-2147483647");
    told("StrAToI", 105);
    n = sign(StrNCaselessCompare("Quick\011\337 lazy-dog  \311T\311  ", "Quick\011\337 lazy-dog  \311T\311  ", 7));
    told("StrNCaselessCompare", 106);
    DateToAscii(9, 6, 1977, (DateFormatType)5, out);
    told("DateToAscii", 107);
    StrCopy(out, "x, "); StrNCat(out, "\337\011it's\011supercalifragilistic\0111,234.5\012-7, ", 21);
    told("StrNCat", 108);
    StrCopy(out, "-12,345,678"); StrLocalizeNumber(out, 32, 44);
    told("StrLocalizeNumber", 109);
    n = sign(StrNCaselessCompare("lazy-dog\012", "lazy\351dog\012", 4));
    told("StrNCaselessCompare", 110);
    n = DaysInMonth(6, 1939);
    told("DaysInMonth", 111);
    n = sign(StrNCompare("\337\011", "A\011", 0));
    told("StrNCompare", 112);
    n = sign(StrCompare("\311T\311 caf\351 ", "\311T\311 caf\351 "));
    told("StrCompare", 113);
    FntSetFont((FontID)0); n = FntWordWrap("\306on\012Quick\012", 142);
    told("FntWordWrap", 114);
    StrCopy(out, "A.B, na\357ve, "); StrNCat(out, "na\357ve  lazy-dog, \337, BROWN, it's ", 35);
    told("StrNCat", 115);
    FntSetFont((FontID)0); n = FntCharsWidth("o fox\011fox  1,234.5 \214\012", 5);
    told("FntCharsWidth", 116);
    StrCopy(out, "-5"); StrDelocalizeNumber(out, 46, 44);
    told("StrDelocalizeNumber", 117);
    dated(0x6DAAFED5UL, 0L);
    told("TimSecondsToDateTime", 118);
    StrIToA(out, 6L);
    told("StrIToA", 119);
}

static void part4(void)
{
    n = StrPrintF(out, "%% %03lu %9s", 0L, "12 it's ");
    told("StrPrintF", 120);
    StrCopy(out, "-5"); StrDelocalizeNumber(out, 32, 44);
    told("StrDelocalizeNumber", 121);
    n = StrPrintF(out, "a %3hX % *d %+hx %-+*hu", (Int16)0, (Int16)9, (Int16)87, (Int16)86, (Int16)13, (Int16)-10565);
    told("StrPrintF", 122);
    FntSetFont((FontID)7); fits("-7, -7, \306on x  o  ", 73, 18);
    told("FntCharsInWidth", 123);
    StrCopy(out, ".5"); StrLocalizeNumber(out, 39, 46);
    told("StrLocalizeNumber", 124);
    n = where("caf\351 fox, fox  \337 1,234.5  ", StrChr(kept, 120));
    told("StrChr", 125);
    StrIToA(out, 2147483647L);
    told("StrIToA", 126);
    StrCopy(out, "no, no."); StrLocalizeNumber(out, 32, 44);
    told("StrLocalizeNumber", 127);
    dated(0xD32B273CUL, 0L);
    told("TimSecondsToDateTime", 128);
    n = sign(StrNCompare("fox, \214, BROWN ", "fox, \214, BROWz ", 8));
    told("StrNCompare", 129);
    n = sign(StrNCompare("1,234.5 x, ", "1,234.Z x, ", 6));
    told("StrNCompare", 130);
    n = where("na\357ve ", StrChr(kept, 32));
    told("StrChr", 131);
    n = StrPrintF(out, "% 07Ld%8c", 2147483647L, 98);
    told("StrPrintF", 132);
    StrIToH(out, 621L);
    told("StrIToH", 133);
    n = StrPrintF(out, "a %+ 4lX%7Lx%-+02d", 694L, 2147483647L, (Int16)-19697);
    told("StrPrintF", 134);
    n = sign(StrCaselessCompare("1,234.5  supercalifragilistic the  \337 -7, ", "1,234.5  supercalifragilistic the  \337 -7, "));
    told("StrCaselessCompare", 135);
    n = adjusted(1948, 10, 16, 1L);
    told("DateAdjust", 136);
    FntSetFont((FontID)1); n = FntCharsWidth("12\012\337, ", 6);
    told("FntCharsWidth", 137);
    StrCopy(out, "1.234,56"); StrDelocalizeNumber(out, 39, 46);
    told("StrDelocalizeNumber", 138);
    FntSetFont((FontID)1); n = FntCharsWidth("12  ", 2);
    told("FntCharsWidth", 139);
    n = where("", StrStr(kept, ""));
    told("StrStr", 140);
    StrIToA(out, 0L);
    told("StrIToA", 141);
    n = sign(StrCaselessCompare("1,234.5\011\214 o, A.B\012", "1,234.5\011  o, A.B\012"));
    told("StrCaselessCompare", 142);
    TimeToAscii(3, 13, (TimeFormatType)7, out);
    told("TimeToAscii", 143);
    n = sign(StrCompare("lazy-dog it's ", "-azy-dog it's "));
    told("StrCompare", 144);
    StrIToA(out, 0L);
    told("StrIToA", 145);
    StrCopy(out, "1.2.3"); StrLocalizeNumber(out, 44, 46);
    told("StrLocalizeNumber", 146);
    FntSetFont((FontID)2); n = FntCharsWidth("-7\011o ", 4);
    told("FntCharsWidth", 147);
    n = where("A.B x\011A.B ", StrChr(kept, 120));
    told("StrChr", 148);
    n = sign(StrNCaselessCompare("lazy-dog  12\012", "lazy", 4));
    told("StrNCaselessCompare", 149);
}

static void part5(void)
{
    n = sign(StrNCompare("Quick\012lazy-dog x\01212 ", "Q", 10));
    told("StrNCompare", 150);
    n = sign(StrCaselessCompare("caf\351 lazy-dog  \311T\311  it's ", "caf\351 lazy-dog  \311T\311  it's "));
    told("StrCaselessCompare", 151);
    StrIToA(out, -834L);
    told("StrIToA", 152);
    FntSetFont((FontID)1); n = FntWordWrap("-7\012caf\351\012fox, ", 125);
    told("FntWordWrap", 153);
    n = StrPrintF(out, "%-3x %1hu %-+1Lx", (Int16)-11130, (Int16)-20, 937L);
    told("StrPrintF", 154);
    n = adjusted(1966, 3, 14, 30L);
    told("DateAdjust", 155);
    StrIToA(out, -1L);
    told("StrIToA", 156);
    n = where("lazy-dog\011the ", StrStr(kept, "zz"));
    told("StrStr", 157);
    n = sign(StrNCompare("12 12, supercalifragilistic\011BROWN ", "12 1 , su", 1));
    told("StrNCompare", 158);
    FntSetFont((FontID)1); n = FntLineWidth("Quick, lazy-dog fox\011", 12);
    told("FntLineWidth", 159);
    n = StrAToI("+270167436x");
    told("StrAToI", 160);
    FntSetFont((FontID)7); n = FntLineWidth("caf\351\011x\012lazy-dog the\011x ", 13);
    told("FntLineWidth", 161);
    n = sign(StrCaselessCompare("12\012", "1"));
    told("StrCaselessCompare", 162);
    StrToLower(out, "\311T\311  the na\357ve \337\012");
    told("StrToLower", 163);
    n = sign(StrCompare("\337 ", ""));
    told("StrCompare", 164);
    n = sign(StrCompare("it's  \337 -7\012\337 BROWN ", "it's  \337 -7\012\337 BROWNa"));
    told("StrCompare", 165);
    n = sign(StrCaselessCompare("12, caf\351\011fox, \214\011", "12"));
    told("StrCaselessCompare", 166);
    TimeToAscii(10, 21, (TimeFormatType)6, out);
    told("TimeToAscii", 167);
    StrCopy(out, "no, no."); StrLocalizeNumber(out, 32, 44);
    told("StrLocalizeNumber", 168);
    n = StrPrintF(out, "%% %6Ld,%01u", 1005148439L, (Int16)11488);
    told("StrPrintF", 169);
    StrToLower(out, "x\011caf\351 fox, -7, 12, ");
    told("StrToLower", 170);
    StrCopy(out, "-5"); StrDelocalizeNumber(out, 32, 44);
    told("StrDelocalizeNumber", 171);
    n = sign(StrNCaselessCompare("", "", 7));
    told("StrNCaselessCompare", 172);
    n = StrPrintF(out, "%% %+6LX%+6Ld%+ 1lX", 0L, 2147483647L, -197L);
    told("StrPrintF", 173);
    FntSetFont((FontID)1); n = FntWordWrap("na\357ve 1,234.5 -7, ", 72);
    told("FntWordWrap", 174);
    StrIToA(out, -194L);
    told("StrIToA", 175);
    n = sign(StrNCaselessCompare("lazy-dog\012\306on fox  o 12\012", "lazyedog", 10));
    told("StrNCaselessCompare", 176);
    n = StrPrintF(out, "%% %-+2Lx%-09hi%+ *s% -12hu", 2147483647L, (Int16)0, (Int16)10, "fox lazy-dog\011", (Int16)-26878);
    told("StrPrintF", 177);
    n = StrPrintF(out, "%% % -*hu%-+hi%11li", (Int16)9, (Int16)53, (Int16)26450, 2147483647L);
    told("StrPrintF", 178);
    StrCopy(out, "1.2.3"); StrLocalizeNumber(out, 44, 46);
    told("StrLocalizeNumber", 179);
}

static void part6(void)
{
    FntSetFont((FontID)1); n = FntWordWrap("\337 caf\351 ", 120);
    told("FntWordWrap", 180);
    StrIToH(out, -829L);
    told("StrIToH", 181);
    n = adjusted(1929, 12, 23, -31L);
    told("DateAdjust", 182);
    DateToDOWDMFormat(9, 15, 1948, (DateFormatType)12, out);
    told("DateToDOWDMFormat", 183);
    n = where("Quick\011o\0121,234.5, Quick ", StrChr(kept, 32));
    told("StrChr", 184);
    FntSetFont((FontID)0); n = FntLineWidth("", 0);
    told("FntLineWidth", 185);
    StrCopy(out, "no, no."); StrLocalizeNumber(out, 39, 46);
    told("StrLocalizeNumber", 186);
    n = where("", StrChr(kept, 0));
    told("StrChr", 187);
    StrIToA(out, 2147483647L);
    told("StrIToA", 188);
    n = sign(StrNCaselessCompare("fox\011", "Aox\011", 0));
    told("StrNCaselessCompare", 189);
    n = where("fox A.B, supercalifragilistic  12 ", StrChr(kept, 233));
    told("StrChr", 190);
    StrIToA(out, 0L);
    told("StrIToA", 191);
    StrIToA(out, -8L);
    told("StrIToA", 192);
    FntSetFont((FontID)0); fits("fox\011Quick 1,234.5\011", 6, 18);
    told("FntCharsInWidth", 193);
    FntSetFont((FontID)2); n = FntCharsWidth("lazy-dog\012", 8);
    told("FntCharsWidth", 194);
    n = days(1951, 12, 25);
    told("DateToDays", 195);
    FntSetFont((FontID)7); n = FntLineWidth("", 0);
    told("FntLineWidth", 196);
    n = sign(StrNCompare("", "", 6));
    told("StrNCompare", 197);
    FntSetFont((FontID)0); n = FntCharsWidth("", 0);
    told("FntCharsWidth", 198);
    n = StrPrintF(out, "%lx,%-+03u,%*hd", 682383542L, (Int16)-31, (Int16)4, (Int16)-93);
    told("StrPrintF", 199);
    StrCopy(out, ".5"); StrLocalizeNumber(out, 39, 46);
    told("StrLocalizeNumber", 200);
    n = sign(StrCaselessCompare("the it's ", "the et's "));
    told("StrCaselessCompare", 201);
    StrIToA(out, -137L);
    told("StrIToA", 202);
    StrCopy(out, "Quick\012"); StrNCat(out, "caf\351\011lazy-dog ", 25);
    told("StrNCat", 203);
    n = sign(StrCaselessCompare("lazy-dog ", "laz -dog "));
    told("StrCaselessCompare", 204);
    n = StrPrintF(out, "% -12u", (Int16)0);
    told("StrPrintF", 205);
    n = adjusted(1970, 4, 11, -1L);
    told("DateAdjust", 206);
    FntSetFont((FontID)1); n = FntWordWrap("\337 1,234.5, x \306on, ", 23);
    told("FntWordWrap", 207);
    n = sign(StrNCompare("it's  supercalifragilistic\011it's\011", "it's  supercalifrag-listic\011it's\011", 8));
    told("StrNCompare", 208);
    n = StrPrintF(out, "%% %-10lu % 2s %-09X %-+*Lu", 1248307272L, "", (Int16)0, (Int16)12, -762L);
    told("StrPrintF", 209);
}

static void part7(void)
{
    StrIToH(out, 4L);
    told("StrIToH", 210);
    n = StrAToI(" 0");
    told("StrAToI", 211);
    StrNCopy(out, "\306on \214\011na\357ve -7 \214 ", 17);
    told("StrNCopy", 212);
    StrNCopy(out, "caf\351 x \306on  12  it's ", 3);
    told("StrNCopy", 213);
    n = StrAToI("+1 5");
    told("StrAToI", 214);
    TimeToAscii(6, 49, (TimeFormatType)7, out);
    told("TimeToAscii", 215);
    StrCopy(out, "o\012"); StrNCat(out, "12 12  12\011supercalifragilistic\011\306on, ", 37);
    told("StrNCat", 216);
    n = StrPrintF(out, "% 01ld%+ 05c%*i% c", 0L, 85, (Int16)3, (Int16)0, 104);
    told("StrPrintF", 217);
    n = sign(StrCompare("BROWN x\011supercalifragilistic\011\337 x ", "BROWN x\011supercalifragiliatic\011\337 x "));
    told("StrCompare", 218);
    n = StrPrintF(out, "%% % -2lu%5li%+*ld", 2147483647L, -484L, (Int16)-4, 0L);
    told("StrPrintF", 219);
    dated(0x36412360UL, 86400L);
    told("TimSecondsToDateTime", 220);
    TimeToAscii(9, 26, (TimeFormatType)0, out);
    told("TimeToAscii", 221);
    StrToLower(out, "Quick  -7\011");
    told("StrToLower", 222);
    StrCopy(out, "-12,345,678"); StrLocalizeNumber(out, 44, 46);
    told("StrLocalizeNumber", 223);
    FntSetFont((FontID)7); n = FntWordWrap("it's 1,234.5, it's na\357ve \337 ", 110);
    told("FntWordWrap", 224);
    StrCopy(out, "lazy-dog\012supercalifr"); StrNCat(out, "Quick  ", 24);
    told("StrNCat", 225);
    dated(0x47FFCFEEUL, 0L);
    told("TimSecondsToDateTime", 226);
    n = StrPrintF(out, "%% %s,%7d", "", (Int16)-90);
    told("StrPrintF", 227);
    n = sign(StrCompare("lazy-dog  o ", "lazy-doZ  o "));
    told("StrCompare", 228);
    TimeToAscii(8, 17, (TimeFormatType)8, out);
    told("TimeToAscii", 229);
    n = sign(StrCompare("lazy-dog fox o  ", "lazy-da"));
    told("StrCompare", 230);
    dated(0xB20C0CFBUL, -86400L);
    told("TimSecondsToDateTime", 231);
    StrToLower(out, "1,234.5, supercalifragilistic A.B o\011");
    told("StrToLower", 232);
    StrNCopy(out, "12\012\337 ", 38);
    told("StrNCopy", 233);
    dated(0xA6EB5100UL, 0L);
    told("TimSecondsToDateTime", 234);
    dated(0x8B09A2DCUL, 86400L);
    told("TimSecondsToDateTime", 235);
    TimeToAscii(2, 9, (TimeFormatType)3, out);
    told("TimeToAscii", 236);
    StrCopy(out, "12 345,6"); StrDelocalizeNumber(out, 32, 44);
    told("StrDelocalizeNumber", 237);
    TimeToAscii(3, 19, (TimeFormatType)7, out);
    told("TimeToAscii", 238);
    n = where("\311T\311 na\357ve\012the  the, x ", StrStr(kept, "O"));
    told("StrStr", 239);
}

static void part8(void)
{
    StrCopy(out, "1'234.5"); StrDelocalizeNumber(out, 32, 44);
    told("StrDelocalizeNumber", 240);
    StrCopy(out, "-12,345,678"); StrLocalizeNumber(out, 46, 44);
    told("StrLocalizeNumber", 241);
    n = where("1,234.5\012", StrStr(kept, "\351"));
    told("StrStr", 242);
    n = StrPrintF(out, "a %*hu % -5hd %-3hx %-+10ld", (Int16)1, (Int16)1903, (Int16)0, (Int16)-58, 0L);
    told("StrPrintF", 243);
    n = where("\337, \306on Quick, 12 ", StrChr(kept, 120));
    told("StrChr", 244);
    DateToDOWDMFormat(4, 12, 1927, (DateFormatType)1, out);
    told("DateToDOWDMFormat", 245);
    StrCopy(out, "no, no."); StrLocalizeNumber(out, 39, 46);
    told("StrLocalizeNumber", 246);
    StrCopy(out, "o, "); StrNCat(out, "\306on  lazy-dog \311T\311\012the ", 19);
    told("StrNCat", 247);
    n = StrPrintF(out, "a %+ 5hX", (Int16)9108);
    told("StrPrintF", 248);
    StrCopy(out, ""); StrNCat(out, "caf\351\011", 10);
    told("StrNCat", 249);
    StrCopy(out, "o "); StrNCat(out, "x\012BROWN -7\011fox\012", 19);
    told("StrNCat", 250);
    DateToDOWDMFormat(2, 24, 2001, (DateFormatType)4, out);
    told("DateToDOWDMFormat", 251);
    n = where("1,234.5 ", StrChr(kept, 0));
    told("StrChr", 252);
    n = where("fox\012the  \214 ", StrStr(kept, "fox"));
    told("StrStr", 253);
    FntSetFont((FontID)1); n = FntLineWidth("", 0);
    told("FntLineWidth", 254);
    n = sign(StrNCompare("A.B  ", "", 7));
    told("StrNCompare", 255);
    DateToDOWDMFormat(11, 18, 1948, (DateFormatType)3, out);
    told("DateToDOWDMFormat", 256);
    FntSetFont((FontID)7); fits("A.B, \306on  BROWN\012", 76, 16);
    told("FntCharsInWidth", 257);
    n = StrPrintF(out, "%4x", (Int16)0);
    told("StrPrintF", 258);
    StrCopy(out, "1,234.56"); StrLocalizeNumber(out, 46, 44);
    told("StrLocalizeNumber", 259);
    FntSetFont((FontID)0); n = FntCharsWidth("\306on ", 4);
    told("FntCharsWidth", 260);
    StrIToA(out, 0L);
    told("StrIToA", 261);
    n = sign(StrCaselessCompare("\311T\311 \337 ", "\311T\311 \337 "));
    told("StrCaselessCompare", 262);
    FntSetFont((FontID)2); n = FntCharsWidth("supercalifragilistic  it's caf\351 x ", 32);
    told("FntCharsWidth", 263);
    DateToDOWDMFormat(8, 16, 1968, (DateFormatType)11, out);
    told("DateToDOWDMFormat", 264);
    StrNCopy(out, "BROWN\011x -7  o\012o ", 9);
    told("StrNCopy", 265);
    n = StrPrintF(out, "%3d", (Int16)0);
    told("StrPrintF", 266);
    n = sign(StrNCaselessCompare("", "", 9));
    told("StrNCaselessCompare", 267);
    n = where("", StrStr(kept, "zz"));
    told("StrStr", 268);
    n = StrAToI("-475.9");
    told("StrAToI", 269);
}

static void part9(void)
{
    FntSetFont((FontID)0); fits("", 90, 0);
    told("FntCharsInWidth", 270);
    StrIToA(out, 899L);
    told("StrIToA", 271);
    n = where("Quick, \337\011Quick ", StrChr(kept, 233));
    told("StrChr", 272);
    DateToAscii(1, 28, 1954, (DateFormatType)3, out);
    told("DateToAscii", 273);
    n = StrPrintF(out, "a % Ld", 0L);
    told("StrPrintF", 274);
    StrIToH(out, 2147483647L);
    told("StrIToH", 275);
    n = sign(StrCompare("12\011A.B x, supercalifragilistic  it's\012", "12\011A.B x, supercalifaagilistic  it's"));
    told("StrCompare", 276);
    n = StrAToI("+879");
    told("StrAToI", 277);
    TimeToAscii(2, 32, (TimeFormatType)5, out);
    told("TimeToAscii", 278);
    StrNCopy(out, "", 15);
    told("StrNCopy", 279);
    FntSetFont((FontID)7); n = FntCharsWidth("", 0);
    told("FntCharsWidth", 280);
    n = StrPrintF(out, "%% %+X%09ld%Ld%+2u", (Int16)-18177, -697L, -1934021391L, (Int16)-9);
    told("StrPrintF", 281);
    FntSetFont((FontID)1); n = FntLineWidth("na\357ve  fox BROWN  ", 16);
    told("FntLineWidth", 282);
    n = StrPrintF(out, "a %2Ld,%11Lu,%*hX,% -10hd", 3L, -731159359L, (Int16)11, (Int16)0, (Int16)0);
    told("StrPrintF", 283);
    FntSetFont((FontID)0); fits("BROWN 12 the\011\214, ", 18, 16);
    told("FntCharsInWidth", 284);
    n = where("\214 ", StrStr(kept, "E"));
    told("StrStr", 285);
    StrIToA(out, -909L);
    told("StrIToA", 286);
    n = sign(StrCompare("na\357ve\012it's\012fox, ", "na\357ve\012it'szfox, "));
    told("StrCompare", 287);
    n = StrPrintF(out, "% u %+5lx %6i", (Int16)-27802, 1147703013L, (Int16)0);
    told("StrPrintF", 288);
    StrCopy(out, "1,234.56"); StrDelocalizeNumber(out, 46, 44);
    told("StrDelocalizeNumber", 289);
    StrNCopy(out, "supercalifragilistic  Quick, na\357ve \306on, ", 22);
    told("StrNCopy", 290);
    n = StrPrintF(out, "%% %9d,%+ 8ld,%-2Ld,%u", (Int16)0, 0L, 0L, (Int16)85);
    told("StrPrintF", 291);
    n = StrPrintF(out, "%% % 11hu% 08s%+03c%-*c", (Int16)-6, "supercalifragilistic", 40, (Int16)-1, 119);
    told("StrPrintF", 292);
    StrCopy(out, "1,234.56"); StrLocalizeNumber(out, 39, 46);
    told("StrLocalizeNumber", 293);
    TimeToAscii(4, 14, (TimeFormatType)2, out);
    told("TimeToAscii", 294);
    n = StrAToI(" 4 5");
    told("StrAToI", 295);
    StrIToH(out, 0L);
    told("StrIToH", 296);
    n = where("caf\351  12 the \311T\311 ", StrChr(kept, 233));
    told("StrChr", 297);
    FntSetFont((FontID)1); fits("\311T\311\012fox o \214  \311T\311 ", 18, 17);
    told("FntCharsInWidth", 298);
    n = where("fox\011\306on na\357ve 12  fox  ", StrStr(kept, "zz"));
    told("StrStr", 299);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    part0();
    part1();
    part2();
    part3();
    part4();
    part5();
    part6();
    part7();
    part8();
    part9();
    probeEnd();
    return 0;
}
