/*
 * 300 calls of the String Manager, of the Font Manager's measuring of text
 * and of the dates' and times' routines, their arguments made in a
 * pseudo-random order, seed 2. Each record is the call's number, what it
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
    n = StrPrintF(out, "%% %*X", (Int16)-3, (Int16)63);
    told("StrPrintF", 0);
    StrIToA(out, 826L);
    told("StrIToA", 1);
    StrCopy(out, "12 345,6"); StrDelocalizeNumber(out, 46, 44);
    told("StrDelocalizeNumber", 2);
    n = sign(StrCaselessCompare("\337 ", "\337 "));
    told("StrCaselessCompare", 3);
    n = sign(StrCaselessCompare("o, 1,234.5 \214, ", "o, 1,\31134.5 \214"));
    told("StrCaselessCompare", 4);
    StrIToH(out, 4L);
    told("StrIToH", 5);
    DateToDOWDMFormat(8, 10, 1981, (DateFormatType)11, out);
    told("DateToDOWDMFormat", 6);
    n = where("fox, \337 \214\011lazy-dog Quick, ", StrChr(kept, 120));
    told("StrChr", 7);
    FntSetFont((FontID)0); n = FntWordWrap("", 147);
    told("FntWordWrap", 8);
    n = DayOfMonth(5, 19, 1962);
    told("DayOfMonth", 9);
    n = sign(StrCompare("12 fox  ", "12 fox  "));
    told("StrCompare", 10);
    n = StrPrintF(out, "a %12ld", 1008402650L);
    told("StrPrintF", 11);
    n = StrPrintF(out, "a %LX", -9L);
    told("StrPrintF", 12);
    FntSetFont((FontID)0); n = FntCharsWidth("na\357ve ", 6);
    told("FntCharsWidth", 13);
    n = StrPrintF(out, "a % -07u %3li %c %+5d", (Int16)0, -804L, 65, (Int16)-91);
    told("StrPrintF", 14);
    n = StrPrintF(out, "a % 09s%-+1hi%-*s%2Lx", "\214\011A.B, ", (Int16)0, (Int16)7, "1,234.5 ", 1397556373L);
    told("StrPrintF", 15);
    StrNCopy(out, "fox lazy-dog Quick ", 20);
    told("StrNCopy", 16);
    FntSetFont((FontID)1); n = FntWordWrap("", 125);
    told("FntWordWrap", 17);
    n = sign(StrNCompare("", "", 6));
    told("StrNCompare", 18);
    FntSetFont((FontID)0); n = FntCharsWidth("BROWN caf\351 supercalifragilistic ", 25);
    told("FntCharsWidth", 19);
    n = sign(StrNCompare("BROWN lazy-dog na\357ve  the 1,234.5, ", "BROWN lazy-dog na\357ve  the 1,23-.5, ", 11));
    told("StrNCompare", 20);
    FntSetFont((FontID)2); n = FntWordWrap("\214 o -7  ", 140);
    told("FntWordWrap", 21);
    StrToLower(out, "it's \214 lazy-dog\012o Quick, ");
    told("StrToLower", 22);
    StrToLower(out, "");
    told("StrToLower", 23);
    FntSetFont((FontID)0); n = FntLineWidth("", 0);
    told("FntLineWidth", 24);
    StrIToH(out, 2147483647L);
    told("StrIToH", 25);
    n = where("", StrChr(kept, 120));
    told("StrChr", 26);
    StrCopy(out, "1.234,56"); StrDelocalizeNumber(out, 39, 46);
    told("StrDelocalizeNumber", 27);
    StrIToH(out, 2147483647L);
    told("StrIToH", 28);
    StrIToH(out, 1984177879L);
    told("StrIToH", 29);
}

static void part1(void)
{
    FntSetFont((FontID)7); fits("12\011lazy-dog \311T\311 it's  A.B\012", 45, 26);
    told("FntCharsInWidth", 30);
    n = StrPrintF(out, "%% %-+*Lu %*lu %+ *d %02s", (Int16)2, 2147483647L, (Int16)1, -8L, (Int16)11, (Int16)0, "12\011");
    told("StrPrintF", 31);
    n = StrPrintF(out, "%% %Lu % 3hu % 5X", 0L, (Int16)-81, (Int16)0);
    told("StrPrintF", 32);
    FntSetFont((FontID)0); n = FntLineWidth("lazy-dog -7\01212 na\357ve ", 21);
    told("FntLineWidth", 33);
    FntSetFont((FontID)1); n = FntLineWidth("supercalifragilistic 12  caf\351 ", 14);
    told("FntLineWidth", 34);
    n = where("supercalifragilistic\011\214 na\357ve ", StrChr(kept, 32));
    told("StrChr", 35);
    n = sign(StrCaselessCompare("", ""));
    told("StrCaselessCompare", 36);
    StrNCopy(out, "\306on, ", 24);
    told("StrNCopy", 37);
    n = sign(StrCaselessCompare("BROWN BROWN, ", "BROWN \351ROWN, "));
    told("StrCaselessCompare", 38);
    FntSetFont((FontID)2); n = FntWordWrap("-7\0121,234.5\012", 102);
    told("FntWordWrap", 39);
    FntSetFont((FontID)2); fits("supercalifragilistic\012\214\011\306on\011A.B -7 ", 101, 34);
    told("FntCharsInWidth", 40);
    StrNCopy(out, "12 ", 29);
    told("StrNCopy", 41);
    StrNCopy(out, "", 12);
    told("StrNCopy", 42);
    n = StrAToI(" 111.9");
    told("StrAToI", 43);
    StrCopy(out, "1'234.5"); StrDelocalizeNumber(out, 46, 44);
    told("StrDelocalizeNumber", 44);
    n = StrPrintF(out, "%% %-+5Lu %-lX %-1d", -1116311685L, 2147483647L, (Int16)0);
    told("StrPrintF", 45);
    DateToAscii(9, 15, 1915, (DateFormatType)1, out);
    told("DateToAscii", 46);
    n = StrPrintF(out, "%% %11hd %08hu", (Int16)-88, (Int16)-24864);
    told("StrPrintF", 47);
    StrCopy(out, "1,234.56"); StrLocalizeNumber(out, 39, 46);
    told("StrLocalizeNumber", 48);
    n = sign(StrCompare("BROWN BROWN\01112  Quick ", "BROWN BROWN\011-2  Quick "));
    told("StrCompare", 49);
    dated(0xD15BEBC7UL, -4920233L);
    told("TimSecondsToDateTime", 50);
    n = sign(StrNCompare("\311T\311 ", "\311\351", 4));
    told("StrNCompare", 51);
    FntSetFont((FontID)0); n = FntLineWidth("", 0);
    told("FntLineWidth", 52);
    n = where("\306on\011A.B\01212\0111,234.5 ", StrChr(kept, 111));
    told("StrChr", 53);
    TimeToAscii(8, 44, (TimeFormatType)7, out);
    told("TimeToAscii", 54);
    StrCopy(out, "1.234,56"); StrDelocalizeNumber(out, 46, 44);
    told("StrDelocalizeNumber", 55);
    TimeToAscii(20, 44, (TimeFormatType)8, out);
    told("TimeToAscii", 56);
    n = sign(StrCaselessCompare("", ""));
    told("StrCaselessCompare", 57);
    StrCopy(out, "the, -7 "); StrNCat(out, "-7\012fox\012o 1,234.5  -7  ", 30);
    told("StrNCat", 58);
    n = DaysInMonth(4, 1936);
    told("DaysInMonth", 59);
}

static void part2(void)
{
    StrCopy(out, "na\357ve, "); StrNCat(out, "\311T\311\012lazy-dog ", 27);
    told("StrNCat", 60);
    StrNCopy(out, "caf\351  Quick \311T\311, lazy-dog\012", 37);
    told("StrNCopy", 61);
    n = sign(StrCompare("\214, supercalifragilistic, x o Quick ", "\214, supercalifragilistic, x o Quick "));
    told("StrCompare", 62);
    dated(0xB630FAFBUL, -60L);
    told("TimSecondsToDateTime", 63);
    DateToAscii(5, 21, 1925, (DateFormatType)7, out);
    told("DateToAscii", 64);
    n = sign(StrCompare("-7\011A.B, \214 fox\012", "-7\011A.B- \214 fox\012"));
    told("StrCompare", 65);
    n = DaysInMonth(11, 1939);
    told("DaysInMonth", 66);
    StrToLower(out, "");
    told("StrToLower", 67);
    StrCopy(out, "o\012Quick\011"); StrNCat(out, "\311T\311 A.B -7 ", 26);
    told("StrNCat", 68);
    n = StrPrintF(out, "%% %-+li,%+ ld,% -10u,%-+*Lu", 2147483647L, -4L, (Int16)0, (Int16)4, -622009109L);
    told("StrPrintF", 69);
    n = StrPrintF(out, "%7hd% -07c", (Int16)-26124, 56);
    told("StrPrintF", 70);
    n = StrPrintF(out, "a % *lu%+u%7u", (Int16)3, -1671343730L, (Int16)0, (Int16)-12480);
    told("StrPrintF", 71);
    StrIToA(out, 962L);
    told("StrIToA", 72);
    StrCopy(out, "no, no."); StrLocalizeNumber(out, 46, 44);
    told("StrLocalizeNumber", 73);
    TimeToAscii(0, 16, (TimeFormatType)2, out);
    told("TimeToAscii", 74);
    n = sign(StrCompare("\311T\311  lazy-dog A.B, na\357ve fox ", "\311T\311  lazy-dog A.B, na\357ve fox "));
    told("StrCompare", 75);
    StrIToH(out, 0L);
    told("StrIToH", 76);
    FntSetFont((FontID)1); n = FntCharsWidth("caf\351\011supercalifragilistic na\357ve\012", 18);
    told("FntCharsWidth", 77);
    FntSetFont((FontID)7); fits("\311T\311 \337\011", 29, 6);
    told("FntCharsInWidth", 78);
    StrToLower(out, "na\357ve, \337  Quick  \306on\012");
    told("StrToLower", 79);
    FntSetFont((FontID)7); fits("1,234.5\011caf\351\011o caf\351  BROWN  ", 44, 28);
    told("FntCharsInWidth", 80);
    StrToLower(out, "\214  x ");
    told("StrToLower", 81);
    n = DayOfWeek(1, 27, 1996);
    told("DayOfWeek", 82);
    FntSetFont((FontID)7); n = FntWordWrap("fox o\012caf\351\012", 102);
    told("FntWordWrap", 83);
    TimeToAscii(19, 1, (TimeFormatType)5, out);
    told("TimeToAscii", 84);
    n = StrPrintF(out, "%+ 01i,%+ *i,% -04lu", (Int16)-15, (Int16)2, (Int16)14638, -584L);
    told("StrPrintF", 85);
    FntSetFont((FontID)1); fits("\306on\011it's\011it's\012", 124, 14);
    told("FntCharsInWidth", 86);
    TimeToAscii(23, 8, (TimeFormatType)3, out);
    told("TimeToAscii", 87);
    FntSetFont((FontID)7); n = FntCharsWidth("the ", 1);
    told("FntCharsWidth", 88);
    n = where("lazy-dog the caf\351 ", StrStr(kept, "BR"));
    told("StrStr", 89);
}

static void part3(void)
{
    StrIToA(out, -8L);
    told("StrIToA", 90);
    n = sign(StrCompare("x\011\214, \214 ", "-\011\214, \214 "));
    told("StrCompare", 91);
    n = sign(StrNCompare("", "", 2));
    told("StrNCompare", 92);
    n = sign(StrCaselessCompare("-7  \214, supercalifragilistic 1,234.5 ", "-7  \214, supercalifragilistic 1,234.5 "));
    told("StrCaselessCompare", 93);
    StrIToA(out, 2147483647L);
    told("StrIToA", 94);
    FntSetFont((FontID)2); n = FntLineWidth("lazy-dog\012caf\351, A.B 1,234.5, fox ", 4);
    told("FntLineWidth", 95);
    StrCopy(out, "1'234.5"); StrDelocalizeNumber(out, 46, 44);
    told("StrDelocalizeNumber", 96);
    StrToLower(out, "caf\351\011it's -7 supercalifragilistic, BROWN ");
    told("StrToLower", 97);
    n = sign(StrCompare("supercalifragilistic 1,234.5, ", "supercalifragilistic 1,234.5-"));
    told("StrCompare", 98);
    n = sign(StrNCaselessCompare("1,234.5 \306on\011o  A.B ", "1e234.5 \306on\011o  A.B ", 7));
    told("StrNCaselessCompare", 99);
    n = DayOfMonth(3, 14, 1961);
    told("DayOfMonth", 100);
    StrCopy(out, "1.234,56"); StrDelocalizeNumber(out, 32, 44);
    told("StrDelocalizeNumber", 101);
    StrCopy(out, "no, no."); StrLocalizeNumber(out, 39, 46);
    told("StrLocalizeNumber", 102);
    n = StrPrintF(out, "a %-6lx", 965L);
    told("StrPrintF", 103);
    n = StrPrintF(out, "a %-3hi%-+8x", (Int16)32, (Int16)0);
    told("StrPrintF", 104);
    StrToLower(out, "1,234.5  x\012x  12\011");
    told("StrToLower", 105);
    n = StrPrintF(out, "a %-+*u% -02Lu", (Int16)8, (Int16)-22, -1964619021L);
    told("StrPrintF", 106);
    FntSetFont((FontID)1); fits("12  fox, ", 51, 9);
    told("FntCharsInWidth", 107);
    DateToDOWDMFormat(9, 9, 1971, (DateFormatType)0, out);
    told("DateToDOWDMFormat", 108);
    StrCopy(out, "1,234.56"); StrLocalizeNumber(out, 39, 46);
    told("StrLocalizeNumber", 109);
    n = sign(StrNCompare("12 \306on\011", "12a\306on\011", 0));
    told("StrNCompare", 110);
    StrToLower(out, "12 \311T\311 it's\011BROWN 1,234.5, ");
    told("StrToLower", 111);
    FntSetFont((FontID)7); n = FntLineWidth("", 0);
    told("FntLineWidth", 112);
    n = StrPrintF(out, "% -u % -3c %Ld", (Int16)0, 65, 0L);
    told("StrPrintF", 113);
    n = sign(StrNCompare("\214\011", " \011", 3));
    told("StrNCompare", 114);
    n = StrPrintF(out, "a %02Ld%06lu", 794L, 2147483647L);
    told("StrPrintF", 115);
    StrIToA(out, -1965036491L);
    told("StrIToA", 116);
    StrNCopy(out, "it's\012lazy-dog  caf\351\012A.B  ", 7);
    told("StrNCopy", 117);
    StrCopy(out, "1,234.56"); StrDelocalizeNumber(out, 46, 44);
    told("StrDelocalizeNumber", 118);
    StrCopy(out, ""); StrNCat(out, "", 28);
    told("StrNCat", 119);
}

static void part4(void)
{
    StrNCopy(out, "", 10);
    told("StrNCopy", 120);
    StrIToH(out, -724L);
    told("StrIToH", 121);
    n = StrPrintF(out, "%% %-s% 01lu%-+ld", "", 0L, -8L);
    told("StrPrintF", 122);
    n = where("", StrStr(kept, "O"));
    told("StrStr", 123);
    FntSetFont((FontID)7); fits("-7 1,234.5 Quick\011it's ", 119, 22);
    told("FntCharsInWidth", 124);
    n = StrPrintF(out, "%+5u", (Int16)-18);
    told("StrPrintF", 125);
    n = sign(StrNCaselessCompare("supercalifragilistic  ", "supercalifraeilistic  ", 0));
    told("StrNCaselessCompare", 126);
    StrCopy(out, "1,234.5\011"); StrNCat(out, "", 22);
    told("StrNCat", 127);
    FntSetFont((FontID)7); n = FntCharsWidth("supercalifragilistic o, \311T\311\011it's, supercalifragilistic\012", 7);
    told("FntCharsWidth", 128);
    StrCopy(out, "supercalifragilistic"); StrNCat(out, "-7  A.B ", 33);
    told("StrNCat", 129);
    n = sign(StrNCaselessCompare("", "", 4));
    told("StrNCaselessCompare", 130);
    StrCopy(out, "12 345,6"); StrDelocalizeNumber(out, 44, 46);
    told("StrDelocalizeNumber", 131);
    StrCopy(out, "1'234.5"); StrDelocalizeNumber(out, 44, 46);
    told("StrDelocalizeNumber", 132);
    StrCopy(out, "1.234,56"); StrDelocalizeNumber(out, 46, 44);
    told("StrDelocalizeNumber", 133);
    dated(0x4F4D2954UL, -86400L);
    told("TimSecondsToDateTime", 134);
    TimeToAscii(19, 9, (TimeFormatType)8, out);
    told("TimeToAscii", 135);
    n = StrPrintF(out, "a %02X,%+1ld,%-ld,%-*lu", (Int16)9391, 0L, 0L, (Int16)-1, 2147483647L);
    told("StrPrintF", 136);
    FntSetFont((FontID)2); fits("", 7, 0);
    told("FntCharsInWidth", 137);
    n = StrPrintF(out, "%6lu,% 8hu", 482L, (Int16)10);
    told("StrPrintF", 138);
    n = StrPrintF(out, "% *s %ld %-+7lu %3hu", (Int16)7, "\311T\311\012\306on, ", 0L, -1365490946L, (Int16)0);
    told("StrPrintF", 139);
    n = StrPrintF(out, "a %5li,%*LX", 0L, (Int16)10, 668L);
    told("StrPrintF", 140);
    n = sign(StrNCaselessCompare("supercalifragilistic, \337  -7 it's supercalifragilistic\012", "supercalifragilistie, \337  -7 it's superca", 6));
    told("StrNCaselessCompare", 141);
    n = StrPrintF(out, "a %06hu", (Int16)0);
    told("StrPrintF", 142);
    StrCopy(out, "\337, "); StrNCat(out, "\337 BROWN ", 12);
    told("StrNCat", 143);
    StrNCopy(out, "it's \306on  caf\351  ", 2);
    told("StrNCopy", 144);
    StrToLower(out, "\311T\311  \214 12  caf\351 ");
    told("StrToLower", 145);
    n = where("it's\011it's\011", StrStr(kept, ""));
    told("StrStr", 146);
    n = sign(StrCaselessCompare("1,234.5\012it's, ", "1,2\3514.5\012it's, "));
    told("StrCaselessCompare", 147);
    n = sign(StrNCompare("it's \306on\012", "it'A \306on", 11));
    told("StrNCompare", 148);
    FntSetFont((FontID)2); n = FntWordWrap("the x\012A.B\011", 43);
    told("FntWordWrap", 149);
}

static void part5(void)
{
    StrIToH(out, 3L);
    told("StrIToH", 150);
    n = sign(StrCompare("\214, the \337  \306on, ", "\214, the \337  \306on, "));
    told("StrCompare", 151);
    n = sign(StrNCaselessCompare("BROWN  12 12\011-7 Quick ", "BROWN  12 12\011-7 Qu", 11));
    told("StrNCaselessCompare", 152);
    n = sign(StrNCaselessCompare("it's\01212 BROWN ", "it's\012", 11));
    told("StrNCaselessCompare", 153);
    StrNCopy(out, "o  \214, ", 33);
    told("StrNCopy", 154);
    n = where("lazy-dog\012Quick \337 BROWN, ", StrStr(kept, "fox"));
    told("StrStr", 155);
    n = sign(StrNCaselessCompare("1,234.5\011-7 1,234.5  ", "1,234.5\011-7 1,2z4.5  ", 5));
    told("StrNCaselessCompare", 156);
    StrCopy(out, "no, no."); StrLocalizeNumber(out, 39, 46);
    told("StrLocalizeNumber", 157);
    StrIToH(out, 9L);
    told("StrIToH", 158);
    TimeToAscii(14, 37, (TimeFormatType)6, out);
    told("TimeToAscii", 159);
    StrToLower(out, "\306on \214\011x BROWN \214 ");
    told("StrToLower", 160);
    n = StrPrintF(out, "%-+07d", (Int16)-14273);
    told("StrPrintF", 161);
    n = sign(StrNCompare("fox, caf\351\011\306on\012caf\351 \337 ", "fox, caf\351\011\306on\012caf\351 \337 ", 4));
    told("StrNCompare", 162);
    n = sign(StrNCaselessCompare("x\011", "xa", 6));
    told("StrNCaselessCompare", 163);
    n = where("\337 \214  fox, x\012Quick ", StrChr(kept, 233));
    told("StrChr", 164);
    n = StrPrintF(out, "%+08ld%+ *s%12ld%lX", 2147483647L, (Int16)5, "\214 o ", -6L, 2147483647L);
    told("StrPrintF", 165);
    n = StrPrintF(out, "a %-+05hu", (Int16)27027);
    told("StrPrintF", 166);
    n = sign(StrNCompare("", "", 8));
    told("StrNCompare", 167);
    n = StrPrintF(out, "% 1lx %-+6lX", 2147483647L, 0L);
    told("StrPrintF", 168);
    dated(0xEF310329UL, -86400L);
    told("TimSecondsToDateTime", 169);
    n = where("supercalifragilistic, \311T\311 the na\357ve ", StrStr(kept, ""));
    told("StrStr", 170);
    n = sign(StrCompare("1,234.5\011supercalifragilistic\01212\011", "1,234.5\011supercalifragilistic\01212\011"));
    told("StrCompare", 171);
    FntSetFont((FontID)1); fits("\306on it's\012\337, \306on, \306on ", 136, 21);
    told("FntCharsInWidth", 172);
    StrCopy(out, "Quick \337 "); StrNCat(out, "o ", 24);
    told("StrNCat", 173);
    n = where("the  the\012caf\351, 12\011", StrStr(kept, ""));
    told("StrStr", 174);
    StrIToA(out, 0L);
    told("StrIToA", 175);
    n = StrPrintF(out, "%% %9Lx% -hi%-*i", 2147483647L, (Int16)0, (Int16)4, (Int16)0);
    told("StrPrintF", 176);
    FntSetFont((FontID)7); fits("A.B, o\011-7\012supercalifragilistic lazy-dog, ", 11, 41);
    told("FntCharsInWidth", 177);
    FntSetFont((FontID)7); fits("", 52, 0);
    told("FntCharsInWidth", 178);
    n = StrAToI("+4 5");
    told("StrAToI", 179);
}

static void part6(void)
{
    StrIToH(out, 2147483647L);
    told("StrIToH", 180);
    StrCopy(out, "supercalifragilistic"); StrNCat(out, "A.B\012lazy-dog 1,234.5  fox\012supercalifragilistic  ", 14);
    told("StrNCat", 181);
    n = StrPrintF(out, "a %6x,%*u,% -2c", (Int16)79, (Int16)10, (Int16)10, 71);
    told("StrPrintF", 182);
    n = where("fox\011x, na\357ve it's ", StrStr(kept, " "));
    told("StrStr", 183);
    n = StrPrintF(out, "a % -10Li%7c%-12li", 0L, 114, 675L);
    told("StrPrintF", 184);
    StrIToA(out, -552179642L);
    told("StrIToA", 185);
    n = sign(StrCompare("lazy-dog na\357ve na\357ve  Quick\012BROWN ", "lazy-dog na\357ve na\357ve  Quick\012BROWN "));
    told("StrCompare", 186);
    n = sign(StrNCompare("\214, fox ", "\214, fox ", 4));
    told("StrNCompare", 187);
    FntSetFont((FontID)2); n = FntLineWidth("1,234.5, lazy-dog A.B lazy-dog ", 19);
    told("FntLineWidth", 188);
    n = DaysInMonth(11, 2001);
    told("DaysInMonth", 189);
    n = DayOfWeek(12, 12, 2030);
    told("DayOfWeek", 190);
    DateToAscii(11, 1, 1921, (DateFormatType)9, out);
    told("DateToAscii", 191);
    n = StrPrintF(out, "a % -Lu,%+1lx", 0L, -110L);
    told("StrPrintF", 192);
    n = where("\311T\311\011", StrStr(kept, "E"));
    told("StrStr", 193);
    n = sign(StrNCaselessCompare("o, ", "", 1));
    told("StrNCaselessCompare", 194);
    n = sign(StrNCaselessCompare("fox\01112 \214 ", "fox\011", 3));
    told("StrNCaselessCompare", 195);
    n = sign(StrNCompare("supercalifragilistic supercalifragilistic  ", "supercalifragilistic supercalifragil\311stic  ", 10));
    told("StrNCompare", 196);
    StrToLower(out, "fox the, \311T\311, o Quick\012");
    told("StrToLower", 197);
    n = DayOfWeek(2, 27, 2003);
    told("DayOfWeek", 198);
    n = sign(StrCompare("caf\351 lazy-dog  \214, BROWN\012", "caf\351 lazy-do   \214, BROWN\012"));
    told("StrCompare", 199);
    StrIToH(out, -1L);
    told("StrIToH", 200);
    dated(0xAB366AC0UL, -60L);
    told("TimSecondsToDateTime", 201);
    FntSetFont((FontID)0); fits("na\357ve, \214  lazy-dog it's\011", 105, 24);
    told("FntCharsInWidth", 202);
    FntSetFont((FontID)2); n = FntLineWidth("BROWN\012\337 ", 3);
    told("FntLineWidth", 203);
    n = sign(StrCompare("", ""));
    told("StrCompare", 204);
    StrCopy(out, "1.234,56"); StrDelocalizeNumber(out, 39, 46);
    told("StrDelocalizeNumber", 205);
    n = sign(StrCaselessCompare("\311T\311  ", "\311T\311 A"));
    told("StrCaselessCompare", 206);
    StrToLower(out, "\214 Quick  ");
    told("StrToLower", 207);
    n = sign(StrCaselessCompare("12, x, \214, ", "12, x, Z, "));
    told("StrCaselessCompare", 208);
    StrIToA(out, -3L);
    told("StrIToA", 209);
}

static void part7(void)
{
    n = StrPrintF(out, "%*Lu%*Lu", (Int16)3, 7L, (Int16)7, 0L);
    told("StrPrintF", 210);
    FntSetFont((FontID)2); n = FntCharsWidth("-7  ", 4);
    told("FntCharsWidth", 211);
    n = where("12\011supercalifragilistic supercalifragilistic, x  ", StrStr(kept, "BR"));
    told("StrStr", 212);
    n = StrAToI(" 10x");
    told("StrAToI", 213);
    StrIToH(out, 0L);
    told("StrIToH", 214);
    FntSetFont((FontID)1); n = FntLineWidth("fox na\357ve \214 \306on \306on ", 7);
    told("FntLineWidth", 215);
    FntSetFont((FontID)0); n = FntCharsWidth("\306on\011", 1);
    told("FntCharsWidth", 216);
    TimeToAscii(7, 22, (TimeFormatType)5, out);
    told("TimeToAscii", 217);
    TimeToAscii(17, 30, (TimeFormatType)3, out);
    told("TimeToAscii", 218);
    n = sign(StrCaselessCompare("\311T\311\011o\011", "\311T\311\011o\011"));
    told("StrCaselessCompare", 219);
    dated(0x76206092UL, -60L);
    told("TimSecondsToDateTime", 220);
    n = sign(StrNCaselessCompare("\311T\311 na\357ve 1,234.5 ", "\311T\311 na\357ve 1,234.5 ", 6));
    told("StrNCaselessCompare", 221);
    StrCopy(out, "supercalifragilistic"); StrNCat(out, "supercalifragilistic  ", 13);
    told("StrNCat", 222);
    StrToLower(out, "fox, o 12\0121,234.5, ");
    told("StrToLower", 223);
    n = sign(StrNCaselessCompare("\337\01212 A.B na\357ve  ", "\337\01212 A.B na\357ve  ", 0));
    told("StrNCaselessCompare", 224);
    n = StrAToI("-0x");
    told("StrAToI", 225);
    StrToLower(out, "\214\011fox ");
    told("StrToLower", 226);
    FntSetFont((FontID)1); n = FntLineWidth("12  lazy-dog\011\337 1,234.5, ", 7);
    told("FntLineWidth", 227);
    n = DaysInMonth(12, 1962);
    told("DaysInMonth", 228);
    FntSetFont((FontID)7); n = FntLineWidth("x  x\011-7, caf\351\011", 1);
    told("FntLineWidth", 229);
    StrCopy(out, ""); StrNCat(out, "\214 fox\012", 28);
    told("StrNCat", 230);
    n = StrPrintF(out, "%% %-*hu", (Int16)8, (Int16)9991);
    told("StrPrintF", 231);
    StrCopy(out, "no, no."); StrLocalizeNumber(out, 44, 46);
    told("StrLocalizeNumber", 232);
    n = where("Quick it's ", StrStr(kept, ""));
    told("StrStr", 233);
    TimeToAscii(20, 28, (TimeFormatType)3, out);
    told("TimeToAscii", 234);
    StrCopy(out, "\311T\311 "); StrNCat(out, "it's BROWN supercalifragilistic, lazy-dog 1,234.5\011", 19);
    told("StrNCat", 235);
    StrNCopy(out, "x  \311T\311  ", 5);
    told("StrNCopy", 236);
    n = StrPrintF(out, "%% %+ hu%-+i% 8ld", (Int16)0, (Int16)0, 2147483647L);
    told("StrPrintF", 237);
    n = sign(StrNCaselessCompare("caf\351 o\012it's lazy-dog it's ", "caf\351 o\012it's lazy-dog itzs ", 0));
    told("StrNCaselessCompare", 238);
    n = sign(StrCaselessCompare("it's A.B the x it's ", "it's A.B tZe x it's "));
    told("StrCaselessCompare", 239);
}

static void part8(void)
{
    n = StrPrintF(out, "%+ lu %01s %i % 04s", 1L, "na\357ve\012", (Int16)0, "\306on\0121,234.5\012");
    told("StrPrintF", 240);
    n = StrPrintF(out, "a % -hd % 8i % 02lu", (Int16)-23127, (Int16)21351, 2147483647L);
    told("StrPrintF", 241);
    DateToDOWDMFormat(6, 23, 1987, (DateFormatType)5, out);
    told("DateToDOWDMFormat", 242);
    n = StrPrintF(out, "% s%+ c%+02i% -6X", "\306on ", 108, (Int16)-68, (Int16)0);
    told("StrPrintF", 243);
    n = StrPrintF(out, "% -8lX,% -01ld,%*hu", 2147483647L, 1175940719L, (Int16)12, (Int16)0);
    told("StrPrintF", 244);
    StrCopy(out, "1,234.56"); StrDelocalizeNumber(out, 39, 46);
    told("StrDelocalizeNumber", 245);
    StrIToA(out, -2L);
    told("StrIToA", 246);
    n = where("Quick  the\011Quick, na\357ve the ", StrChr(kept, 0));
    told("StrChr", 247);
    n = sign(StrCaselessCompare("BROWN ", ""));
    told("StrCaselessCompare", 248);
    n = where("\214\011\337 12 ", StrStr(kept, "fox"));
    told("StrStr", 249);
    FntSetFont((FontID)1); n = FntCharsWidth("na\357ve 1,234.5 ", 6);
    told("FntCharsWidth", 250);
    StrToLower(out, "-7\012Quick  -7 ");
    told("StrToLower", 251);
    FntSetFont((FontID)1); n = FntWordWrap("supercalifragilistic\011na\357ve fox, ", 100);
    told("FntWordWrap", 252);
    StrIToA(out, 408L);
    told("StrIToA", 253);
    n = StrAToI("+10");
    told("StrAToI", 254);
    dated(0xE71178E5UL, 3455408L);
    told("TimSecondsToDateTime", 255);
    n = StrPrintF(out, "% -*lx", (Int16)3, 0L);
    told("StrPrintF", 256);
    StrCopy(out, "12 345,6"); StrDelocalizeNumber(out, 32, 44);
    told("StrDelocalizeNumber", 257);
    n = sign(StrCompare("\214 it's x\012", "\214 it'- x\012"));
    told("StrCompare", 258);
    n = adjusted(1926, 1, 8, -1L);
    told("DateAdjust", 259);
    n = days(1952, 5, 3);
    told("DateToDays", 260);
    n = sign(StrNCaselessCompare("-7 ", "-7-", 10));
    told("StrNCaselessCompare", 261);
    TimeToAscii(12, 26, (TimeFormatType)7, out);
    told("TimeToAscii", 262);
    DateToDOWDMFormat(9, 2, 1951, (DateFormatType)3, out);
    told("DateToDOWDMFormat", 263);
    StrCopy(out, "-5"); StrDelocalizeNumber(out, 46, 44);
    told("StrDelocalizeNumber", 264);
    FntSetFont((FontID)7); n = FntLineWidth("Quick, it's ", 6);
    told("FntLineWidth", 265);
    StrCopy(out, "A.B, "); StrNCat(out, "supercalifragilistic Quick, ", 22);
    told("StrNCat", 266);
    FntSetFont((FontID)0); n = FntWordWrap("12  fox  lazy-dog\0111,234.5 the ", 73);
    told("FntWordWrap", 267);
    FntSetFont((FontID)2); n = FntCharsWidth("lazy-dog, 12 o\0121,234.5 ", 10);
    told("FntCharsWidth", 268);
    StrIToA(out, -825L);
    told("StrIToA", 269);
}

static void part9(void)
{
    n = sign(StrNCaselessCompare("Quick BROWN caf\351 caf\351 lazy-dog  ", "Quick BROWN caf\351 caf\351 laz--do", 8));
    told("StrNCaselessCompare", 270);
    n = where("caf\351, 1,234.5\011na\357ve, 1,234.5\011\311T\311\011", StrChr(kept, 0));
    told("StrChr", 271);
    n = StrPrintF(out, "%% %-*lu", (Int16)2, 0L);
    told("StrPrintF", 272);
    n = sign(StrCompare("\306on\011caf\351 -7\012o\011", "\306Zn\011caf\351 -7\012o\011"));
    told("StrCompare", 273);
    TimeToAscii(11, 30, (TimeFormatType)1, out);
    told("TimeToAscii", 274);
    DateToAscii(11, 28, 1948, (DateFormatType)10, out);
    told("DateToAscii", 275);
    n = DaysInMonth(5, 1958);
    told("DaysInMonth", 276);
    n = where("the\011fox\011\306on, \337 x  ", StrStr(kept, "\351"));
    told("StrStr", 277);
    FntSetFont((FontID)0); n = FntWordWrap("Quick\012\214  -7\012", 12);
    told("FntWordWrap", 278);
    n = where("lazy-dog, ", StrStr(kept, "o"));
    told("StrStr", 279);
    n = StrPrintF(out, "%% %-+10s", "caf\351  ");
    told("StrPrintF", 280);
    StrCopy(out, "12  lazy-dog\011"); StrNCat(out, "A.B\01112, it's the\011lazy-dog, ", 27);
    told("StrNCat", 281);
    n = where("\311T\311 lazy-dog  ", StrChr(kept, 233));
    told("StrChr", 282);
    n = sign(StrNCompare("na\357ve, \306on\012it's the 12  ", "na\357ve, \306on\012at's the 12", 3));
    told("StrNCompare", 283);
    n = StrPrintF(out, "%% %+ 7hd,%+hX,% 7lu,% -ld", (Int16)16, (Int16)-30387, 2147483647L, -7L);
    told("StrPrintF", 284);
    n = sign(StrCaselessCompare("-7  12 fox\012", "\3117  12 fox\012"));
    told("StrCaselessCompare", 285);
    n = DaysInMonth(6, 1909);
    told("DaysInMonth", 286);
    n = sign(StrNCaselessCompare("", "", 7));
    told("StrNCaselessCompare", 287);
    n = where("", StrChr(kept, 0));
    told("StrChr", 288);
    FntSetFont((FontID)0); n = FntCharsWidth("x, caf\351\011fox fox x ", 15);
    told("FntCharsWidth", 289);
    n = StrAToI("+950.9");
    told("StrAToI", 290);
    n = sign(StrCaselessCompare("12  ", ""));
    told("StrCaselessCompare", 291);
    FntSetFont((FontID)1); n = FntCharsWidth("", 0);
    told("FntCharsWidth", 292);
    StrCopy(out, "\306on  "); StrNCat(out, "A.B\012supercalifragilistic\0111,234.5\0121,234.5, ", 29);
    told("StrNCat", 293);
    n = sign(StrCompare("the \214\012", "the \214\012"));
    told("StrCompare", 294);
    n = StrPrintF(out, "%% %X%05ld% u%-+08lu", (Int16)8293, -227L, (Int16)47, 0L);
    told("StrPrintF", 295);
    FntSetFont((FontID)0); n = FntLineWidth("caf\351 na\357ve \306on  ", 1);
    told("FntLineWidth", 296);
    n = StrPrintF(out, "%% %1lX%06ld%11lX", 1085259457L, 2147483647L, 7L);
    told("StrPrintF", 297);
    StrCopy(out, "1.234,56"); StrDelocalizeNumber(out, 46, 44);
    told("StrDelocalizeNumber", 298);
    StrCopy(out, "1.234,56"); StrDelocalizeNumber(out, 39, 46);
    told("StrDelocalizeNumber", 299);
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
