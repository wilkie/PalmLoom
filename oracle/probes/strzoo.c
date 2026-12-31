/*
 * 300 calls of the String Manager, of the Font Manager's measuring of text
 * and of the dates' and times' routines, their arguments made in a
 * pseudo-random order, seed 1. Each record is the call's number, what it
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
    n = sign(StrCompare("supercalifragilistic  \306on  12\011\337  ", "s"));
    told("StrCompare", 0);
    StrIToH(out, -7L);
    told("StrIToH", 1);
    n = StrPrintF(out, "%4c", 125);
    told("StrPrintF", 2);
    n = sign(StrNCaselessCompare("\214\011x caf\351, ", "\214\011x aaf\351, ", 8));
    told("StrNCaselessCompare", 3);
    n = DayOfWeek(3, 21, 1979);
    told("DayOfWeek", 4);
    FntSetFont((FontID)7); n = FntWordWrap("\337 A.B\012\337  \214, fox\012", 12);
    told("FntWordWrap", 5);
    StrNCopy(out, "\306on  ", 27);
    told("StrNCopy", 6);
    dated(0xC69D4BD8UL, 0L);
    told("TimSecondsToDateTime", 7);
    StrCopy(out, "lazy-dog \311T\311 "); StrNCat(out, "\337 \306on  \337 \311T\311 \337\011", 36);
    told("StrNCat", 8);
    StrCopy(out, "1.2.3"); StrLocalizeNumber(out, 46, 44);
    told("StrLocalizeNumber", 9);
    StrCopy(out, "1'234.5"); StrDelocalizeNumber(out, 32, 44);
    told("StrDelocalizeNumber", 10);
    n = where("x\011A.B\012the, \306on o\012", StrStr(kept, "zz"));
    told("StrStr", 11);
    n = sign(StrNCompare("A.B\012\337 caf\351\012", "A.B\012\337\351caf\351\012", 8));
    told("StrNCompare", 12);
    StrCopy(out, "1,234.56"); StrDelocalizeNumber(out, 46, 44);
    told("StrDelocalizeNumber", 13);
    FntSetFont((FontID)0); n = FntLineWidth("o\011o 12 o, ", 0);
    told("FntLineWidth", 14);
    FntSetFont((FontID)2); fits("12\012BROWN ", 74, 9);
    told("FntCharsInWidth", 15);
    n = StrPrintF(out, "% 6lx % *u", 0L, (Int16)9, (Int16)-96);
    told("StrPrintF", 16);
    FntSetFont((FontID)7); n = FntWordWrap("na\357ve\012", 139);
    told("FntWordWrap", 17);
    n = sign(StrNCaselessCompare("o\012\337, 12 it's\011\311T\311\011", "o\012\337, 12 iz's\011\311T\311\011", 0));
    told("StrNCaselessCompare", 18);
    n = where("", StrChr(kept, 111));
    told("StrChr", 19);
    n = where("\306on \311T\311 ", StrChr(kept, 111));
    told("StrChr", 20);
    StrCopy(out, "-5"); StrDelocalizeNumber(out, 46, 44);
    told("StrDelocalizeNumber", 21);
    StrCopy(out, "lazy-dog the "); StrNCat(out, "o, ", 33);
    told("StrNCat", 22);
    n = StrPrintF(out, "%% %s,%*lx", "lazy-dog  ", (Int16)0, 0L);
    told("StrPrintF", 23);
    dated(0xE9367ED9UL, 60L);
    told("TimSecondsToDateTime", 24);
    n = where("lazy-dog o ", StrStr(kept, "\351"));
    told("StrStr", 25);
    n = StrPrintF(out, "%% % -1lu,%4li,%*lx,%-+03u", 1410922416L, 0L, (Int16)-4, 812L, (Int16)11);
    told("StrPrintF", 26);
    StrCopy(out, "1,234.56"); StrDelocalizeNumber(out, 32, 44);
    told("StrDelocalizeNumber", 27);
    n = StrPrintF(out, "a %+ lX %+12Lx %hX", 2017832666L, -371L, (Int16)-42);
    told("StrPrintF", 28);
    n = StrAToI("+2147483647");
    told("StrAToI", 29);
}

static void part1(void)
{
    n = sign(StrNCaselessCompare("the ", "th- ", 11));
    told("StrNCaselessCompare", 30);
    n = StrPrintF(out, "%-x", (Int16)0);
    told("StrPrintF", 31);
    FntSetFont((FontID)2); fits("A.B, ", 78, 5);
    told("FntCharsInWidth", 32);
    n = StrPrintF(out, "a % hu,%-+*s", (Int16)-355, (Int16)10, "");
    told("StrPrintF", 33);
    n = sign(StrCaselessCompare("\337  o\012", "\337 zo\012"));
    told("StrCaselessCompare", 34);
    n = sign(StrCompare("A.B\012-7  ", "AZB\012-7  "));
    told("StrCompare", 35);
    n = sign(StrCaselessCompare("caf\351\011supercalifragilistic\011\214 \214 ", "caf\351\011supercalifragili\311tic\011\214 \214 "));
    told("StrCaselessCompare", 36);
    FntSetFont((FontID)1); n = FntCharsWidth("caf\351\011lazy-dog 1,234.5\011", 2);
    told("FntCharsWidth", 37);
    FntSetFont((FontID)2); fits("it's \311T\311 \337 o\011", 141, 13);
    told("FntCharsInWidth", 38);
    StrIToA(out, -151275794L);
    told("StrIToA", 39);
    TimeToAscii(1, 31, (TimeFormatType)6, out);
    told("TimeToAscii", 40);
    FntSetFont((FontID)2); n = FntCharsWidth("caf\351 \337, fox 1,234.5\011the ", 4);
    told("FntCharsWidth", 41);
    FntSetFont((FontID)7); fits("o it's, 1,234.5  na\357ve, ", 101, 24);
    told("FntCharsInWidth", 42);
    n = sign(StrCaselessCompare("na\357ve  lazy-dog ", "na\357ve  lazy-dAg "));
    told("StrCaselessCompare", 43);
    n = where("\311T\311\012", StrStr(kept, ""));
    told("StrStr", 44);
    n = sign(StrNCompare("na\357ve, the lazy-dog lazy-dog ", "na\357ve, the lazy-dZ", 4));
    told("StrNCompare", 45);
    dated(0x6B82ED5CUL, 60L);
    told("TimSecondsToDateTime", 46);
    DateToAscii(12, 1, 1979, (DateFormatType)10, out);
    told("DateToAscii", 47);
    n = StrPrintF(out, "a %+ 5s", "it's\011\337  ");
    told("StrPrintF", 48);
    StrCopy(out, "-5"); StrDelocalizeNumber(out, 32, 44);
    told("StrDelocalizeNumber", 49);
    FntSetFont((FontID)1); n = FntWordWrap("o  \337\011A.B\011na\357ve o\011", 115);
    told("FntWordWrap", 50);
    TimeToAscii(23, 44, (TimeFormatType)1, out);
    told("TimeToAscii", 51);
    StrNCopy(out, "12 A.B\011-7, the  1,234.5, ", 18);
    told("StrNCopy", 52);
    n = sign(StrCaselessCompare("", ""));
    told("StrCaselessCompare", 53);
    TimeToAscii(11, 58, (TimeFormatType)4, out);
    told("TimeToAscii", 54);
    FntSetFont((FontID)0); n = FntLineWidth("\311T\311 1,234.5  -7\012na\357ve 12 ", 2);
    told("FntLineWidth", 55);
    StrIToA(out, -94L);
    told("StrIToA", 56);
    StrCopy(out, "1,234.56"); StrLocalizeNumber(out, 32, 44);
    told("StrLocalizeNumber", 57);
    n = StrPrintF(out, "a %+07lX,%+10x,%+ 5u", 250L, (Int16)2502, (Int16)83);
    told("StrPrintF", 58);
    FntSetFont((FontID)1); fits("12 1,234.5 1,234.5 ", 101, 19);
    told("FntCharsInWidth", 59);
}

static void part2(void)
{
    n = StrAToI("-2147483647.9");
    told("StrAToI", 60);
    n = StrAToI("-0.9");
    told("StrAToI", 61);
    n = sign(StrNCompare("1,234.5 caf\351 lazy-dog ", "\311,234.5 caf\351 lazy-dog ", 6));
    told("StrNCompare", 62);
    DateToAscii(11, 5, 1911, (DateFormatType)0, out);
    told("DateToAscii", 63);
    dated(0x89778FB7UL, -86400L);
    told("TimSecondsToDateTime", 64);
    n = sign(StrCompare("", ""));
    told("StrCompare", 65);
    FntSetFont((FontID)7); fits("", 23, 0);
    told("FntCharsInWidth", 66);
    n = sign(StrNCompare("", "", 2));
    told("StrNCompare", 67);
    FntSetFont((FontID)7); n = FntWordWrap("1,234.5\011supercalifragilistic  ", 84);
    told("FntWordWrap", 68);
    n = DayOfMonth(1, 19, 1948);
    told("DayOfMonth", 69);
    FntSetFont((FontID)7); n = FntCharsWidth("it's\012A.B \214\011x\012", 11);
    told("FntCharsWidth", 70);
    n = where("lazy-dog A.B Quick, fox  Quick, ", StrStr(kept, ""));
    told("StrStr", 71);
    n = StrPrintF(out, "%+ li% 12d", 0L, (Int16)-76);
    told("StrPrintF", 72);
    StrCopy(out, "-5"); StrDelocalizeNumber(out, 39, 46);
    told("StrDelocalizeNumber", 73);
    StrNCopy(out, "", 9);
    told("StrNCopy", 74);
    n = days(1978, 9, 1);
    told("DateToDays", 75);
    StrIToA(out, 7L);
    told("StrIToA", 76);
    StrToLower(out, "caf\351\011-7\011");
    told("StrToLower", 77);
    StrCopy(out, ".5"); StrLocalizeNumber(out, 39, 46);
    told("StrLocalizeNumber", 78);
    StrNCopy(out, "\214, \214 A.B\012", 4);
    told("StrNCopy", 79);
    n = sign(StrCompare("", ""));
    told("StrCompare", 80);
    DateToDOWDMFormat(6, 26, 1998, (DateFormatType)4, out);
    told("DateToDOWDMFormat", 81);
    TimeToAscii(21, 14, (TimeFormatType)2, out);
    told("TimeToAscii", 82);
    n = StrPrintF(out, "% -05Ld", 305871851L);
    told("StrPrintF", 83);
    n = sign(StrCaselessCompare("supercalifragilistic\011the, caf\351 supercalifragilistic ", "supercalifragilistic\011the, caf\351 supercalifragilistic "));
    told("StrCaselessCompare", 84);
    n = sign(StrNCaselessCompare("na\357ve caf\351, \214  ", "na\357ve caf\351, \214  ", 4));
    told("StrNCaselessCompare", 85);
    StrToLower(out, "the\012");
    told("StrToLower", 86);
    FntSetFont((FontID)7); fits("\337\012\337, \311T\311\012", 10, 9);
    told("FntCharsInWidth", 87);
    StrIToA(out, 2147483647L);
    told("StrIToA", 88);
    FntSetFont((FontID)2); n = FntWordWrap("A.B\012x\012", 134);
    told("FntWordWrap", 89);
}

static void part3(void)
{
    StrToLower(out, "\214\012\214 \337  lazy-dog ");
    told("StrToLower", 90);
    n = sign(StrCompare("na\357ve BROWN\011\306on A.B  ", "na\357ve BROWN\011\306on A.B  "));
    told("StrCompare", 91);
    StrIToA(out, 0L);
    told("StrIToA", 92);
    n = where("-7, \306on  it's, ", StrStr(kept, "\351"));
    told("StrStr", 93);
    StrIToH(out, -468L);
    told("StrIToH", 94);
    DateToDOWDMFormat(12, 14, 1974, (DateFormatType)5, out);
    told("DateToDOWDMFormat", 95);
    n = sign(StrNCompare("o A.B \311T\311 na\357ve\011Quick ", "o A.\311 \311T\311 na\357ve\011Quick ", 1));
    told("StrNCompare", 96);
    StrIToH(out, 2147483647L);
    told("StrIToH", 97);
    dated(0x7ACE7783UL, 60L);
    told("TimSecondsToDateTime", 98);
    dated(0x1B17A754UL, 86400L);
    told("TimSecondsToDateTime", 99);
    TimeToAscii(17, 58, (TimeFormatType)3, out);
    told("TimeToAscii", 100);
    FntSetFont((FontID)0); n = FntLineWidth("caf\351\011\337 the\011A.B ", 14);
    told("FntLineWidth", 101);
    n = where("", StrChr(kept, 120));
    told("StrChr", 102);
    StrCopy(out, "-12,345,678"); StrLocalizeNumber(out, 32, 44);
    told("StrLocalizeNumber", 103);
    StrToLower(out, "lazy-dog\012\214 Quick  o ");
    told("StrToLower", 104);
    n = where("1,234.5 -7\01212  ", StrStr(kept, "fox"));
    told("StrStr", 105);
    n = StrAToI(" 2147483647 5");
    told("StrAToI", 106);
    StrCopy(out, "-12,345,678"); StrLocalizeNumber(out, 32, 44);
    told("StrLocalizeNumber", 107);
    n = StrPrintF(out, "%% %X,%-+2c,% 11Ld,% lu", (Int16)0, 50, -1L, -549510156L);
    told("StrPrintF", 108);
    n = where("", StrStr(kept, "zz"));
    told("StrStr", 109);
    n = StrAToI("+2147483647 5");
    told("StrAToI", 110);
    StrIToH(out, 2147483647L);
    told("StrIToH", 111);
    StrNCopy(out, "\311T\311 \214\012-7 12 ", 39);
    told("StrNCopy", 112);
    StrCopy(out, "-12,345,678"); StrLocalizeNumber(out, 46, 44);
    told("StrLocalizeNumber", 113);
    n = sign(StrNCompare("-7\012the x  ", "-e\012the x", 5));
    told("StrNCompare", 114);
    StrCopy(out, "1,234.56"); StrDelocalizeNumber(out, 46, 44);
    told("StrDelocalizeNumber", 115);
    DateToAscii(4, 16, 1989, (DateFormatType)5, out);
    told("DateToAscii", 116);
    n = sign(StrCompare("o \311T\311 A.B ", "o \311T\311 A.Ba"));
    told("StrCompare", 117);
    n = StrPrintF(out, "a %-+2hi% -*hu% -d", (Int16)-32691, (Int16)7, (Int16)-633, (Int16)86);
    told("StrPrintF", 118);
    n = DayOfWeek(10, 14, 2010);
    told("DayOfWeek", 119);
}

static void part4(void)
{
    FntSetFont((FontID)1); fits("na\357ve\0111,234.5\012", 14, 14);
    told("FntCharsInWidth", 120);
    n = StrAToI(" 572.9");
    told("StrAToI", 121);
    FntSetFont((FontID)2); n = FntCharsWidth("Quick ", 6);
    told("FntCharsWidth", 122);
    dated(0x6E96F9B8UL, 86400L);
    told("TimSecondsToDateTime", 123);
    StrCopy(out, "12 345,6"); StrDelocalizeNumber(out, 39, 46);
    told("StrDelocalizeNumber", 124);
    n = sign(StrCompare("the  ", "Ahe  "));
    told("StrCompare", 125);
    StrCopy(out, ""); StrNCat(out, "it's o -7\012", 35);
    told("StrNCat", 126);
    n = where("", StrStr(kept, " "));
    told("StrStr", 127);
    StrIToH(out, -634L);
    told("StrIToH", 128);
    n = StrPrintF(out, "a %+09c", 83);
    told("StrPrintF", 129);
    DateToAscii(5, 15, 1975, (DateFormatType)11, out);
    told("DateToAscii", 130);
    TimeToAscii(10, 49, (TimeFormatType)8, out);
    told("TimeToAscii", 131);
    n = DayOfWeek(7, 26, 1955);
    told("DayOfWeek", 132);
    StrIToA(out, 1481091187L);
    told("StrIToA", 133);
    FntSetFont((FontID)2); n = FntWordWrap("caf\351 BROWN ", 98);
    told("FntWordWrap", 134);
    n = where("na\357ve BROWN BROWN, 12\012", StrStr(kept, "zz"));
    told("StrStr", 135);
    TimeToAscii(7, 36, (TimeFormatType)2, out);
    told("TimeToAscii", 136);
    StrCopy(out, "1,234.56"); StrDelocalizeNumber(out, 44, 46);
    told("StrDelocalizeNumber", 137);
    FntSetFont((FontID)0); n = FntWordWrap("\311T\311 it's\011lazy-dog\012", 61);
    told("FntWordWrap", 138);
    StrIToH(out, -187L);
    told("StrIToH", 139);
    n = sign(StrNCaselessCompare("1,234.5\012caf\351 ", "1,23Z.5\012caf\351 ", 0));
    told("StrNCaselessCompare", 140);
    n = where("lazy-dog lazy-dog \306on, 12, ", StrChr(kept, 32));
    told("StrChr", 141);
    n = sign(StrCaselessCompare("A.B\011", "A.B"));
    told("StrCaselessCompare", 142);
    n = DayOfMonth(11, 17, 1938);
    told("DayOfMonth", 143);
    n = where("the  BROWN\012fox\012\306on \311T\311 ", StrStr(kept, ""));
    told("StrStr", 144);
    n = DaysInMonth(9, 2009);
    told("DaysInMonth", 145);
    StrIToH(out, 0L);
    told("StrIToH", 146);
    FntSetFont((FontID)7); fits("", 54, 0);
    told("FntCharsInWidth", 147);
    StrIToH(out, 2147483647L);
    told("StrIToH", 148);
    StrCopy(out, "-12,345,678"); StrLocalizeNumber(out, 32, 44);
    told("StrLocalizeNumber", 149);
}

static void part5(void)
{
    n = sign(StrNCaselessCompare("it's, lazy-dog, ", "it's, lazy-dog, ", 0));
    told("StrNCaselessCompare", 150);
    StrCopy(out, "fox BROWN  "); StrNCat(out, "", 35);
    told("StrNCat", 151);
    n = StrPrintF(out, "a % *li,% 6c,%c", (Int16)11, 533L, 83, 75);
    told("StrPrintF", 152);
    FntSetFont((FontID)2); fits("the \311T\311, Quick\012\214  ", 128, 18);
    told("FntCharsInWidth", 153);
    FntSetFont((FontID)7); n = FntLineWidth("the\012fox caf\351\01212 ", 16);
    told("FntLineWidth", 154);
    StrToLower(out, "A.B\012supercalifragilistic ");
    told("StrToLower", 155);
    n = StrPrintF(out, "%05Ld", -462L);
    told("StrPrintF", 156);
    FntSetFont((FontID)0); n = FntWordWrap("the, \337 \306on, ", 140);
    told("FntWordWrap", 157);
    n = StrAToI(" 1349182856 5");
    told("StrAToI", 158);
    StrToLower(out, "fox\012x  1,234.5 1,234.5 lazy-dog ");
    told("StrToLower", 159);
    n = StrPrintF(out, "a %-X%d%+ 6u% 10lu", (Int16)0, (Int16)13, (Int16)-7178, 2147483647L);
    told("StrPrintF", 160);
    DateToDOWDMFormat(9, 26, 2030, (DateFormatType)9, out);
    told("DateToDOWDMFormat", 161);
    TimeToAscii(18, 48, (TimeFormatType)6, out);
    told("TimeToAscii", 162);
    TimeToAscii(16, 28, (TimeFormatType)3, out);
    told("TimeToAscii", 163);
    FntSetFont((FontID)0); n = FntCharsWidth("\214  1,234.5, lazy-dog  ", 11);
    told("FntCharsWidth", 164);
    FntSetFont((FontID)2); n = FntLineWidth("", 0);
    told("FntLineWidth", 165);
    n = where("the, caf\351, lazy-dog, ", StrChr(kept, 111));
    told("StrChr", 166);
    n = sign(StrNCompare("Quick\011BROWN A.B  it's\012BROWN ", "Quick\011BROWN A.B  it'z\012BROWN ", 8));
    told("StrNCompare", 167);
    FntSetFont((FontID)0); n = FntWordWrap("it's  -7, \311T\311, \214, ", 50);
    told("FntWordWrap", 168);
    StrToLower(out, "lazy-dog\012");
    told("StrToLower", 169);
    n = sign(StrNCaselessCompare("12 1,234.5\011\311T\311\011lazy-dog 1,234.5 ", "12 1,234.5\011\311T\311\011lazy-dog 1,234.5 ", 7));
    told("StrNCaselessCompare", 170);
    StrNCopy(out, "it's ", 24);
    told("StrNCopy", 171);
    StrToLower(out, "caf\351 o\012\337\011\214 ");
    told("StrToLower", 172);
    FntSetFont((FontID)1); n = FntLineWidth("it's\011na\357ve  o \306on\012", 13);
    told("FntLineWidth", 173);
    StrIToA(out, 53L);
    told("StrIToA", 174);
    n = sign(StrCompare("\214 A.B ", "\351 A.B "));
    told("StrCompare", 175);
    n = StrPrintF(out, "a %hd", (Int16)-5065);
    told("StrPrintF", 176);
    DateToAscii(8, 2, 1988, (DateFormatType)5, out);
    told("DateToAscii", 177);
    n = StrPrintF(out, "%02lX", 2147483647L);
    told("StrPrintF", 178);
    n = sign(StrNCompare("it's ", "At's ", 3));
    told("StrNCompare", 179);
}

static void part6(void)
{
    n = where("12 na\357ve 12 the 12  ", StrChr(kept, 0));
    told("StrChr", 180);
    StrIToH(out, 3L);
    told("StrIToH", 181);
    StrCopy(out, "1'234.5"); StrDelocalizeNumber(out, 32, 44);
    told("StrDelocalizeNumber", 182);
    StrCopy(out, "BROWN "); StrNCat(out, "caf\351  \311T\311\012", 9);
    told("StrNCat", 183);
    n = where("BROWN\011x\0111,234.5 fox ", StrChr(kept, 120));
    told("StrChr", 184);
    n = StrPrintF(out, "%% %-2c%+ 09hu", 41, (Int16)29);
    told("StrPrintF", 185);
    FntSetFont((FontID)1); n = FntLineWidth("\311T\311\012it's\011fox, \311T\311 A.B ", 10);
    told("FntLineWidth", 186);
    DateToDOWDMFormat(1, 7, 1928, (DateFormatType)3, out);
    told("DateToDOWDMFormat", 187);
    StrCopy(out, "no, no."); StrLocalizeNumber(out, 39, 46);
    told("StrLocalizeNumber", 188);
    DateToDOWDMFormat(3, 5, 1957, (DateFormatType)2, out);
    told("DateToDOWDMFormat", 189);
    StrIToA(out, 248L);
    told("StrIToA", 190);
    n = StrPrintF(out, "%-u", (Int16)-66);
    told("StrPrintF", 191);
    n = StrAToI("1021894929x");
    told("StrAToI", 192);
    n = StrAToI("+0");
    told("StrAToI", 193);
    n = where("it's ", StrChr(kept, 111));
    told("StrChr", 194);
    StrToLower(out, "\214\01112\011caf\351\012");
    told("StrToLower", 195);
    StrNCopy(out, "-7 12  fox BROWN\012", 37);
    told("StrNCopy", 196);
    FntSetFont((FontID)1); n = FntCharsWidth("\311T\311  ", 5);
    told("FntCharsWidth", 197);
    n = sign(StrNCaselessCompare("", "", 3));
    told("StrNCaselessCompare", 198);
    n = StrPrintF(out, "a %07i,%+ lX,%-8ld,%7s", (Int16)85, 0L, 1651138077L, "");
    told("StrPrintF", 199);
    n = sign(StrCompare("caf\351 ", "caf\351 "));
    told("StrCompare", 200);
    StrCopy(out, "-12,345,678"); StrLocalizeNumber(out, 32, 44);
    told("StrLocalizeNumber", 201);
    StrCopy(out, "1,234.56"); StrLocalizeNumber(out, 32, 44);
    told("StrLocalizeNumber", 202);
    StrToLower(out, "1,234.5  \337  fox, ");
    told("StrToLower", 203);
    StrCopy(out, "1.234,56"); StrDelocalizeNumber(out, 39, 46);
    told("StrDelocalizeNumber", 204);
    StrCopy(out, "\337 "); StrNCat(out, "fox na\357ve\012supercalifragilistic ", 27);
    told("StrNCat", 205);
    StrIToA(out, 2147483647L);
    told("StrIToA", 206);
    n = StrPrintF(out, "a %-+08lx,%06c,%+u,% -LX", 0L, 111, (Int16)-25876, 2147483647L);
    told("StrPrintF", 207);
    FntSetFont((FontID)7); fits("fox  \337 ", 27, 7);
    told("FntCharsInWidth", 208);
    StrCopy(out, "12 345,6"); StrDelocalizeNumber(out, 32, 44);
    told("StrDelocalizeNumber", 209);
}

static void part7(void)
{
    StrNCopy(out, "x  it's 1,234.5  caf\351\011lazy-dog  ", 35);
    told("StrNCopy", 210);
    n = sign(StrNCompare("12 ", "12 ", 0));
    told("StrNCompare", 211);
    FntSetFont((FontID)0); fits("\214 \306on  ", 88, 7);
    told("FntCharsInWidth", 212);
    StrIToA(out, 611L);
    told("StrIToA", 213);
    n = StrAToI("+604x");
    told("StrAToI", 214);
    n = StrPrintF(out, "a %12lu,%+03Lu,%-03LX,%09ld", 6L, -734L, -13098334L, -944692448L);
    told("StrPrintF", 215);
    n = StrPrintF(out, "a % d% -08s%-+07li", (Int16)19697, "\311T\311 ", 0L);
    told("StrPrintF", 216);
    StrCopy(out, "BROWN "); StrNCat(out, "Quick fox  o, x, ", 17);
    told("StrNCat", 217);
    FntSetFont((FontID)0); n = FntCharsWidth("\311T\311 \311T\311\011caf\351\012\306on \337\012", 3);
    told("FntCharsWidth", 218);
    n = sign(StrNCaselessCompare("it's na\357ve BROWN  the\011BROWN ", "it's na\357ve BROWN ", 9));
    told("StrNCaselessCompare", 219);
    StrCopy(out, "1.2.3"); StrLocalizeNumber(out, 46, 44);
    told("StrLocalizeNumber", 220);
    dated(0x5135C190UL, 0L);
    told("TimSecondsToDateTime", 221);
    n = StrPrintF(out, "%% %hd %+*hi %8ld", (Int16)0, (Int16)-3, (Int16)0, 0L);
    told("StrPrintF", 222);
    n = where("fox 1,234.5 na\357ve\012lazy-dog\011", StrStr(kept, "E"));
    told("StrStr", 223);
    FntSetFont((FontID)7); fits("1,234.5 A.B x \311T\311 \306on ", 29, 22);
    told("FntCharsInWidth", 224);
    StrIToA(out, -782L);
    told("StrIToA", 225);
    StrCopy(out, "1,234.5 "); StrNCat(out, "", 23);
    told("StrNCat", 226);
    StrCopy(out, "-5"); StrDelocalizeNumber(out, 32, 44);
    told("StrDelocalizeNumber", 227);
    FntSetFont((FontID)7); n = FntLineWidth("", 0);
    told("FntLineWidth", 228);
    n = DayOfMonth(7, 4, 1929);
    told("DayOfMonth", 229);
    TimeToAscii(6, 10, (TimeFormatType)0, out);
    told("TimeToAscii", 230);
    TimeToAscii(1, 7, (TimeFormatType)8, out);
    told("TimeToAscii", 231);
    StrCopy(out, "-12,345,678"); StrLocalizeNumber(out, 46, 44);
    told("StrLocalizeNumber", 232);
    n = StrPrintF(out, "% *d,%7u", (Int16)5, (Int16)24447, (Int16)-9320);
    told("StrPrintF", 233);
    n = StrPrintF(out, "a %+ 8hd,%07li,%+09Li,%-+1i", (Int16)5395, 2147483647L, 5L, (Int16)23038);
    told("StrPrintF", 234);
    TimeToAscii(16, 53, (TimeFormatType)1, out);
    told("TimeToAscii", 235);
    n = StrAToI("+2147483647");
    told("StrAToI", 236);
    FntSetFont((FontID)0); fits("na\357ve \306on ", 104, 10);
    told("FntCharsInWidth", 237);
    FntSetFont((FontID)7); n = FntCharsWidth("the, lazy-dog\012BROWN  ", 16);
    told("FntCharsWidth", 238);
    n = StrPrintF(out, "%hx", (Int16)-10);
    told("StrPrintF", 239);
}

static void part8(void)
{
    StrNCopy(out, "caf\351 caf\351\012\306on supercalifragilistic ", 39);
    told("StrNCopy", 240);
    n = sign(StrNCaselessCompare("it's\011", "it-s\011", 4));
    told("StrNCaselessCompare", 241);
    DateToAscii(11, 16, 1968, (DateFormatType)10, out);
    told("DateToAscii", 242);
    n = sign(StrCompare("supercalifragilistic ", "superczlifragilis"));
    told("StrCompare", 243);
    FntSetFont((FontID)0); n = FntLineWidth("Quick  \311T\311 1,234.5  fox, ", 24);
    told("FntLineWidth", 244);
    n = sign(StrNCaselessCompare("it's \337, o na\357ve Quick\012", "it's ", 7));
    told("StrNCaselessCompare", 245);
    StrToLower(out, "BROWN the -7 \337 ");
    told("StrToLower", 246);
    n = where("the\011supercalifragilistic, ", StrStr(kept, " "));
    told("StrStr", 247);
    n = StrPrintF(out, "a %+02d% -*ld% -4ld", (Int16)0, (Int16)-4, -6L, 0L);
    told("StrPrintF", 248);
    StrCopy(out, "1.2.3"); StrLocalizeNumber(out, 44, 46);
    told("StrLocalizeNumber", 249);
    n = StrPrintF(out, "%% %*c,%5hx,% -09lu,%7d", (Int16)8, 102, (Int16)45, 2L, (Int16)28657);
    told("StrPrintF", 250);
    n = sign(StrNCaselessCompare("", "", 7));
    told("StrNCaselessCompare", 251);
    StrCopy(out, "no, no."); StrLocalizeNumber(out, 46, 44);
    told("StrLocalizeNumber", 252);
    TimeToAscii(5, 43, (TimeFormatType)5, out);
    told("TimeToAscii", 253);
    n = StrPrintF(out, "%% %4s% 09d%+ lu%+05lu", "\337 ", (Int16)83, 2147483647L, 0L);
    told("StrPrintF", 254);
    n = StrPrintF(out, "%+ 1c,%-*lu", 63, (Int16)2, -1151147869L);
    told("StrPrintF", 255);
    n = StrPrintF(out, "%% %+ 7c,%-+*c,%-+*s", 84, (Int16)-4, 43, (Int16)12, "1,234.5 lazy-dog  ");
    told("StrPrintF", 256);
    n = where("\214  na\357ve\012", StrChr(kept, 233));
    told("StrChr", 257);
    n = where("caf\351\012", StrChr(kept, 0));
    told("StrChr", 258);
    n = sign(StrNCaselessCompare("the it's\011", "the it's\011", 4));
    told("StrNCaselessCompare", 259);
    StrNCopy(out, "", 11);
    told("StrNCopy", 260);
    StrNCopy(out, "", 15);
    told("StrNCopy", 261);
    n = sign(StrCompare("", ""));
    told("StrCompare", 262);
    n = sign(StrCaselessCompare("", ""));
    told("StrCaselessCompare", 263);
    FntSetFont((FontID)0); n = FntLineWidth("", 0);
    told("FntLineWidth", 264);
    StrCopy(out, "no, no."); StrLocalizeNumber(out, 32, 44);
    told("StrLocalizeNumber", 265);
    n = days(2015, 7, 23);
    told("DateToDays", 266);
    n = sign(StrCompare("", ""));
    told("StrCompare", 267);
    StrIToA(out, 2147483647L);
    told("StrIToA", 268);
    n = sign(StrNCompare("\214\01112\011lazy-dog ", "\214\01112\011lazy-dog", 11));
    told("StrNCompare", 269);
}

static void part9(void)
{
    n = sign(StrCompare("\311T\311 \337 1,234.5 the Quick  ", "\311T\311 \337 1,234.5 the  uick  "));
    told("StrCompare", 270);
    n = StrAToI(" 1922877980");
    told("StrAToI", 271);
    n = StrPrintF(out, "%% % -*hi,%-1d,%+ *hd,%+ d", (Int16)8, (Int16)19043, (Int16)0, (Int16)6, (Int16)0, (Int16)0);
    told("StrPrintF", 272);
    FntSetFont((FontID)2); fits("fox 1,234.5, ", 132, 13);
    told("FntCharsInWidth", 273);
    FntSetFont((FontID)2); n = FntCharsWidth("\311T\311 it's\012\306on, na\357ve\012", 12);
    told("FntCharsWidth", 274);
    StrCopy(out, "-5"); StrDelocalizeNumber(out, 44, 46);
    told("StrDelocalizeNumber", 275);
    DateToDOWDMFormat(11, 9, 2003, (DateFormatType)1, out);
    told("DateToDOWDMFormat", 276);
    n = StrPrintF(out, "%s", "");
    told("StrPrintF", 277);
    n = StrPrintF(out, "%% % -*hu,%ld", (Int16)8, (Int16)0, -9L);
    told("StrPrintF", 278);
    DateToAscii(11, 25, 1936, (DateFormatType)8, out);
    told("DateToAscii", 279);
    StrIToA(out, 2147483647L);
    told("StrIToA", 280);
    n = sign(StrNCaselessCompare("the  1,234.5\011\337 it's  ", "the  1,234.5\011\337 it's  ", 4));
    told("StrNCaselessCompare", 281);
    n = StrPrintF(out, "%3x,%-+2hd,%-*lx", (Int16)3409, (Int16)-4401, (Int16)0, 2147483647L);
    told("StrPrintF", 282);
    n = StrPrintF(out, "a %-+06ld %-+5X", 2147483647L, (Int16)13534);
    told("StrPrintF", 283);
    TimeToAscii(1, 10, (TimeFormatType)3, out);
    told("TimeToAscii", 284);
    FntSetFont((FontID)1); fits("na\357ve  -7 \311T\311\011the\012", 121, 18);
    told("FntCharsInWidth", 285);
    dated(0x7E286872UL, -2787492L);
    told("TimSecondsToDateTime", 286);
    n = where("\306on, supercalifragilistic\011-7\012BROWN ", StrChr(kept, 233));
    told("StrChr", 287);
    n = sign(StrCompare("caf\351 caf\351\012-7, ", "caf\351"));
    told("StrCompare", 288);
    n = where("A.B\01112  ", StrStr(kept, " "));
    told("StrStr", 289);
    FntSetFont((FontID)0); n = FntWordWrap("\214  ", 23);
    told("FntWordWrap", 290);
    DateToAscii(1, 17, 1982, (DateFormatType)0, out);
    told("DateToAscii", 291);
    TimeToAscii(1, 21, (TimeFormatType)0, out);
    told("TimeToAscii", 292);
    n = DaysInMonth(10, 1957);
    told("DaysInMonth", 293);
    n = where("fox\011the \311T\311  A.B it's  ", StrChr(kept, 111));
    told("StrChr", 294);
    n = sign(StrNCaselessCompare("\311T\311\012x ", "\311T\311\012xA", 10));
    told("StrNCaselessCompare", 295);
    StrIToH(out, -4L);
    told("StrIToH", 296);
    FntSetFont((FontID)2); fits("", 8, 0);
    told("FntCharsInWidth", 297);
    n = where("", StrStr(kept, "O"));
    told("StrStr", 298);
    TimeToAscii(9, 50, (TimeFormatType)0, out);
    told("TimeToAscii", 299);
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
