/*
 * 300 calls of the String Manager, of the Font Manager's measuring of text
 * and of the dates' and times' routines, their arguments made in a
 * pseudo-random order, seed 3. Each record is the call's number, what it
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
    n = sign(StrNCaselessCompare("x \311T\311\012lazy-dog lazy-dog, ", "x \311T\311\012lazy-dog laZy-do", 7));
    told("StrNCaselessCompare", 0);
    StrCopy(out, "1,234.56"); StrDelocalizeNumber(out, 44, 46);
    told("StrDelocalizeNumber", 1);
    n = sign(StrCaselessCompare("the\012\306on\011o  -7\011", "the\012\306on\011o  -7\011"));
    told("StrCaselessCompare", 2);
    FntSetFont((FontID)7); n = FntWordWrap("na\357ve \214  supercalifragilistic Quick ", 77);
    told("FntWordWrap", 3);
    StrToLower(out, "o x x\011\311T\311 ");
    told("StrToLower", 4);
    n = where("it's\012fox\012supercalifragilistic A.B\011", StrStr(kept, "fox"));
    told("StrStr", 5);
    n = DaysInMonth(2, 1942);
    told("DaysInMonth", 6);
    FntSetFont((FontID)2); fits("supercalifragilistic the  lazy-dog\011", 141, 35);
    told("FntCharsInWidth", 7);
    n = where("12\012the the BROWN  ", StrStr(kept, "the"));
    told("StrStr", 8);
    TimeToAscii(10, 23, (TimeFormatType)2, out);
    told("TimeToAscii", 9);
    StrIToH(out, 6L);
    told("StrIToH", 10);
    StrToLower(out, "1,234.5\01212 -7 A.B, \337  ");
    told("StrToLower", 11);
    DateToDOWDMFormat(1, 21, 1989, (DateFormatType)5, out);
    told("DateToDOWDMFormat", 12);
    TimeToAscii(18, 38, (TimeFormatType)5, out);
    told("TimeToAscii", 13);
    n = sign(StrCaselessCompare("fox, \306on\012", "fox, \306An\012"));
    told("StrCaselessCompare", 14);
    n = StrPrintF(out, "%% %4d%+ u%-*Lx%-+X", (Int16)0, (Int16)8538, (Int16)0, 0L, (Int16)-99);
    told("StrPrintF", 15);
    StrToLower(out, "A.B, \214, 12\011\306on\011");
    told("StrToLower", 16);
    StrCopy(out, "1,234.56"); StrLocalizeNumber(out, 32, 44);
    told("StrLocalizeNumber", 17);
    FntSetFont((FontID)1); n = FntLineWidth("the, ", 4);
    told("FntLineWidth", 18);
    n = StrPrintF(out, "%d %lX % *lu %-+c", (Int16)-25789, 94L, (Int16)8, 2147483647L, 40);
    told("StrPrintF", 19);
    n = StrPrintF(out, "a %9s", "");
    told("StrPrintF", 20);
    StrIToA(out, -1615959856L);
    told("StrIToA", 21);
    FntSetFont((FontID)0); n = FntCharsWidth("\311T\311, Quick\012fox  \311T\311\011lazy-dog, ", 1);
    told("FntCharsWidth", 22);
    StrIToA(out, -854L);
    told("StrIToA", 23);
    StrToLower(out, "supercalifragilistic ");
    told("StrToLower", 24);
    StrIToA(out, 1663627656L);
    told("StrIToA", 25);
    FntSetFont((FontID)0); n = FntWordWrap("x\012Quick\011", 121);
    told("FntWordWrap", 26);
    n = sign(StrCompare("\306on ", ""));
    told("StrCompare", 27);
    n = StrAToI("5 5");
    told("StrAToI", 28);
    FntSetFont((FontID)0); n = FntLineWidth("", 0);
    told("FntLineWidth", 29);
}

static void part1(void)
{
    n = StrPrintF(out, "%+10lu%-+09Ld", 0L, 0L);
    told("StrPrintF", 30);
    StrIToH(out, 0L);
    told("StrIToH", 31);
    DateToDOWDMFormat(5, 22, 2009, (DateFormatType)9, out);
    told("DateToDOWDMFormat", 32);
    n = sign(StrNCompare("the  \337 ", "thZ  \337 ", 2));
    told("StrNCompare", 33);
    StrToLower(out, "\337\012lazy-dog na\357ve  o\011o ");
    told("StrToLower", 34);
    StrIToH(out, -4L);
    told("StrIToH", 35);
    n = sign(StrCompare("lazy-dog\011", "lazy-dog\011"));
    told("StrCompare", 36);
    n = where("supercalifragilistic ", StrStr(kept, "O"));
    told("StrStr", 37);
    StrToLower(out, "");
    told("StrToLower", 38);
    FntSetFont((FontID)0); n = FntWordWrap("", 23);
    told("FntWordWrap", 39);
    n = where("the\011na\357ve\011", StrStr(kept, "\351"));
    told("StrStr", 40);
    n = StrPrintF(out, "%% %-+07hX%-2c% -2s", (Int16)31455, 47, "-7\011");
    told("StrPrintF", 41);
    FntSetFont((FontID)0); n = FntLineWidth("BROWN \214\011", 8);
    told("FntLineWidth", 42);
    StrIToA(out, -398L);
    told("StrIToA", 43);
    n = days(2011, 12, 21);
    told("DateToDays", 44);
    StrCopy(out, "x \311T\311 "); StrNCat(out, "-7\011fox Quick, ", 26);
    told("StrNCat", 45);
    n = where("Quick BROWN \337\011", StrStr(kept, "zz"));
    told("StrStr", 46);
    StrIToA(out, -1850150610L);
    told("StrIToA", 47);
    n = sign(StrCompare("lazy-dog\012it's, ", "lazy-d"));
    told("StrCompare", 48);
    DateToAscii(3, 28, 2005, (DateFormatType)12, out);
    told("DateToAscii", 49);
    DateToDOWDMFormat(6, 26, 1979, (DateFormatType)12, out);
    told("DateToDOWDMFormat", 50);
    StrToLower(out, "caf\351  \214\012-7\011");
    told("StrToLower", 51);
    FntSetFont((FontID)1); n = FntCharsWidth("\214 it's\012", 1);
    told("FntCharsWidth", 52);
    FntSetFont((FontID)7); fits("12 fox lazy-dog, fox\012\306on\011", 28, 25);
    told("FntCharsInWidth", 53);
    DateToAscii(2, 20, 1916, (DateFormatType)0, out);
    told("DateToAscii", 54);
    StrCopy(out, "1.2.3"); StrLocalizeNumber(out, 39, 46);
    told("StrLocalizeNumber", 55);
    n = StrPrintF(out, "%% %02d %-s", (Int16)24513, "");
    told("StrPrintF", 56);
    StrIToH(out, 0L);
    told("StrIToH", 57);
    FntSetFont((FontID)7); fits("\311T\311 fox  \214\0121,234.5 caf\351\012", 57, 24);
    told("FntCharsInWidth", 58);
    n = StrPrintF(out, "% -s,% -03li", "", -245927387L);
    told("StrPrintF", 59);
}

static void part2(void)
{
    StrCopy(out, ""); StrNCat(out, "\311T\311 1,234.5 ", 21);
    told("StrNCat", 60);
    StrIToH(out, 2147483647L);
    told("StrIToH", 61);
    n = StrPrintF(out, "a %+ *lx%-+ld%04s", (Int16)4, 554497282L, -2065558303L, "caf\351  ");
    told("StrPrintF", 62);
    n = StrPrintF(out, "a % -*Ld,%06LX,%-+08c,%+ 12Ld", (Int16)8, 2147483647L, -294L, 123, -1905065475L);
    told("StrPrintF", 63);
    FntSetFont((FontID)7); n = FntWordWrap("caf\351 \311T\311 Quick\012\311T\311 A.B ", 20);
    told("FntWordWrap", 64);
    n = adjusted(1940, 3, 21, 1L);
    told("DateAdjust", 65);
    n = sign(StrNCaselessCompare("A.B\01212\012", "A.B\01212e", 8));
    told("StrNCaselessCompare", 66);
    FntSetFont((FontID)0); n = FntLineWidth("na\357ve\012", 6);
    told("FntLineWidth", 67);
    FntSetFont((FontID)0); n = FntLineWidth("", 0);
    told("FntLineWidth", 68);
    n = where("", StrStr(kept, "o"));
    told("StrStr", 69);
    StrCopy(out, "caf\351  lazy-dog, "); StrNCat(out, "12\011o  lazy-dog, ", 30);
    told("StrNCat", 70);
    n = StrPrintF(out, "% -ld,%-+02lX", 2147483647L, 0L);
    told("StrPrintF", 71);
    n = sign(StrNCompare("fox\011\214 ", "fox\011\214 ", 9));
    told("StrNCompare", 72);
    StrCopy(out, "A.B "); StrNCat(out, "x  \311T\311, A.B  \214  A.B\012", 10);
    told("StrNCat", 73);
    n = sign(StrCaselessCompare("", ""));
    told("StrCaselessCompare", 74);
    n = where("\337 it's  the  \306on ", StrChr(kept, 32));
    told("StrChr", 75);
    StrCopy(out, "-7, \311T\311\011"); StrNCat(out, "fox  \306on BROWN na\357ve \214  ", 33);
    told("StrNCat", 76);
    StrIToA(out, 77L);
    told("StrIToA", 77);
    StrIToA(out, 2147483647L);
    told("StrIToA", 78);
    n = StrPrintF(out, "%% %c%+ 1lu", 33, -958584583L);
    told("StrPrintF", 79);
    FntSetFont((FontID)7); n = FntLineWidth("", 0);
    told("FntLineWidth", 80);
    n = sign(StrNCaselessCompare("o\011\311T\311\01112 the, na\357ve, ", "o\011\311T\351\01112 the, na\357ve, ", 5));
    told("StrNCaselessCompare", 81);
    StrCopy(out, "1,234.56"); StrDelocalizeNumber(out, 44, 46);
    told("StrDelocalizeNumber", 82);
    StrNCopy(out, "Quick, o, na\357ve\012\337\012\306on  ", 24);
    told("StrNCopy", 83);
    StrCopy(out, ".5"); StrLocalizeNumber(out, 32, 44);
    told("StrLocalizeNumber", 84);
    StrCopy(out, ""); StrNCat(out, "A.B BROWN ", 25);
    told("StrNCat", 85);
    StrToLower(out, "supercalifragilistic\012o \214 ");
    told("StrToLower", 86);
    n = StrAToI("0.9");
    told("StrAToI", 87);
    n = sign(StrNCompare("\214  fox, ", "", 5));
    told("StrNCompare", 88);
    n = StrAToI("851219917");
    told("StrAToI", 89);
}

static void part3(void)
{
    n = where("Quick -7 \337 -7  x ", StrChr(kept, 120));
    told("StrChr", 90);
    n = sign(StrCompare("fox A.B it's, it's\011BROWN ", "fox A.B it's, it's\011BzOWN "));
    told("StrCompare", 91);
    n = StrPrintF(out, "a %3Lu", -1816927297L);
    told("StrPrintF", 92);
    StrNCopy(out, "Quick\012", 32);
    told("StrNCopy", 93);
    n = StrPrintF(out, "%% %09s%06lx%*Ld", "-7\011\306on ", -389588855L, (Int16)4, -97L);
    told("StrPrintF", 94);
    n = sign(StrNCompare("na\357ve\011x ", "na\357v", 4));
    told("StrNCompare", 95);
    n = sign(StrCaselessCompare("", ""));
    told("StrCaselessCompare", 96);
    n = sign(StrNCaselessCompare("A.B 1,234.5  12 na\357ve\012-7, ", "A.B 1,234.5  12 na\357ve\012-7, ", 8));
    told("StrNCaselessCompare", 97);
    StrCopy(out, "1,234.56"); StrLocalizeNumber(out, 32, 44);
    told("StrLocalizeNumber", 98);
    n = sign(StrNCaselessCompare("\311T\311 A.B caf\351\012", "\311\351\311 A.B caf\351\012", 6));
    told("StrNCaselessCompare", 99);
    FntSetFont((FontID)7); n = FntCharsWidth("caf\351 -7\011\337\011\311T\311 ", 5);
    told("FntCharsWidth", 100);
    n = sign(StrNCaselessCompare("", "", 9));
    told("StrNCaselessCompare", 101);
    n = StrPrintF(out, "a % *hi,%-02s,% -*lx", (Int16)6, (Int16)14940, "BROWN ", (Int16)-2, -985L);
    told("StrPrintF", 102);
    n = sign(StrCompare("fox\011it's lazy-dog  ", "foA\011it's lazy-dog  "));
    told("StrCompare", 103);
    FntSetFont((FontID)7); fits("A.B Quick, the\011\337 na\357ve\011", 149, 23);
    told("FntCharsInWidth", 104);
    n = sign(StrNCaselessCompare("fox \311T\311 ", "-ox \311T\311 ", 9));
    told("StrNCaselessCompare", 105);
    n = StrPrintF(out, "a %-08x,% -4lX,%*u,%+ 04lX", (Int16)0, 0L, (Int16)8, (Int16)-8328, -1L);
    told("StrPrintF", 106);
    n = StrPrintF(out, "%+*lX,%d", (Int16)13, 4L, (Int16)75);
    told("StrPrintF", 107);
    StrCopy(out, ".5"); StrLocalizeNumber(out, 39, 46);
    told("StrLocalizeNumber", 108);
    FntSetFont((FontID)2); n = FntWordWrap("lazy-dog ", 135);
    told("FntWordWrap", 109);
    n = sign(StrCompare("\337, x  ", "e, x  "));
    told("StrCompare", 110);
    n = sign(StrNCompare("Quick\011\306on x\012-7 ", "Quick\011\306on x\012-7 ", 11));
    told("StrNCompare", 111);
    n = days(2026, 6, 14);
    told("DateToDays", 112);
    n = sign(StrNCaselessCompare("1,234.5  x\011", "1,234.5 zx\011", 11));
    told("StrNCaselessCompare", 113);
    StrNCopy(out, "x  ", 13);
    told("StrNCopy", 114);
    StrToLower(out, "x BROWN Quick\012\337\011");
    told("StrToLower", 115);
    n = sign(StrCaselessCompare("", ""));
    told("StrCaselessCompare", 116);
    StrIToH(out, 0L);
    told("StrIToH", 117);
    StrIToA(out, 940L);
    told("StrIToA", 118);
    n = sign(StrNCaselessCompare("o 1,234.5 ", "o", 3));
    told("StrNCaselessCompare", 119);
}

static void part4(void)
{
    StrCopy(out, ""); StrNCat(out, "A.B, caf\351 ", 14);
    told("StrNCat", 120);
    dated(0x6D9AABF0UL, -86400L);
    told("TimSecondsToDateTime", 121);
    dated(0x080EB909UL, 86400L);
    told("TimSecondsToDateTime", 122);
    n = days(1937, 4, 26);
    told("DateToDays", 123);
    FntSetFont((FontID)0); n = FntCharsWidth("it's 12 lazy-dog x A.B ", 13);
    told("FntCharsWidth", 124);
    FntSetFont((FontID)1); n = FntWordWrap("BROWN\011x, ", 66);
    told("FntWordWrap", 125);
    n = sign(StrCompare("", ""));
    told("StrCompare", 126);
    dated(0x1532F5DDUL, 86400L);
    told("TimSecondsToDateTime", 127);
    FntSetFont((FontID)0); n = FntCharsWidth("x it's\011na\357ve, ", 4);
    told("FntCharsWidth", 128);
    dated(0x637353E5UL, -86400L);
    told("TimSecondsToDateTime", 129);
    StrCopy(out, "-7\012"); StrNCat(out, "1,234.5 lazy-dog na\357ve 12  the  ", 12);
    told("StrNCat", 130);
    n = StrPrintF(out, "a % *c %8hx % 3u %+ ld", (Int16)9, 114, (Int16)0, (Int16)-82, 2147483647L);
    told("StrPrintF", 131);
    n = StrPrintF(out, "a %2x%*lu%6c", (Int16)-17869, (Int16)12, 2147483647L, 43);
    told("StrPrintF", 132);
    FntSetFont((FontID)0); n = FntCharsWidth("x  \311T\311 ", 4);
    told("FntCharsWidth", 133);
    StrNCopy(out, "it's \306on\011\306on  fox  Quick  ", 13);
    told("StrNCopy", 134);
    FntSetFont((FontID)7); n = FntWordWrap("lazy-dog\012it's ", 61);
    told("FntWordWrap", 135);
    StrIToH(out, 0L);
    told("StrIToH", 136);
    n = where("supercalifragilistic  x, caf\351 ", StrStr(kept, "\351"));
    told("StrStr", 137);
    FntSetFont((FontID)1); n = FntWordWrap("caf\351 1,234.5 -7 ", 12);
    told("FntWordWrap", 138);
    n = DaysInMonth(9, 2014);
    told("DaysInMonth", 139);
    StrIToH(out, 627370880L);
    told("StrIToH", 140);
    n = sign(StrNCompare("supercalifragilistic o  1,234.5, A.B\012", "supercalifrag", 4));
    told("StrNCompare", 141);
    StrCopy(out, "1.234,56"); StrDelocalizeNumber(out, 46, 44);
    told("StrDelocalizeNumber", 142);
    n = sign(StrNCompare("o na\357ve\012-7 na\357ve\012\214 ", "o na\357ve\012-7 nZ\357ve\012\214 ", 4));
    told("StrNCompare", 143);
    n = sign(StrNCompare("", "", 3));
    told("StrNCompare", 144);
    n = sign(StrNCaselessCompare("12 \214\012", "1- \214\012", 6));
    told("StrNCaselessCompare", 145);
    n = StrPrintF(out, "%+05hX%*hx%-7hx", (Int16)16, (Int16)5, (Int16)-6488, (Int16)0);
    told("StrPrintF", 146);
    DateToAscii(1, 6, 1985, (DateFormatType)5, out);
    told("DateToAscii", 147);
    n = sign(StrNCaselessCompare("the\012\306on\012", "the\012\306-n", 7));
    told("StrNCaselessCompare", 148);
    FntSetFont((FontID)1); fits("na\357ve, \306on, \337  BROWN fox  ", 117, 26);
    told("FntCharsInWidth", 149);
}

static void part5(void)
{
    StrIToH(out, 0L);
    told("StrIToH", 150);
    n = StrPrintF(out, "%% % *u%11i", (Int16)-4, (Int16)-30839, (Int16)73);
    told("StrPrintF", 151);
    FntSetFont((FontID)0); n = FntWordWrap("", 23);
    told("FntWordWrap", 152);
    dated(0x3399F7F4UL, -60L);
    told("TimSecondsToDateTime", 153);
    n = StrPrintF(out, "a %04X % -09s %6x", (Int16)79, "1,234.5, o\011", (Int16)-26);
    told("StrPrintF", 154);
    n = where("Quick\011\214 ", StrChr(kept, 0));
    told("StrChr", 155);
    StrCopy(out, "1,234.5 na\357ve\011"); StrNCat(out, "A.B \337\011o ", 9);
    told("StrNCat", 156);
    n = DayOfWeek(12, 16, 1953);
    told("DayOfWeek", 157);
    n = StrPrintF(out, "%4d,% -6Lu,%+ 5lu", (Int16)0, 0L, 2147483647L);
    told("StrPrintF", 158);
    n = StrPrintF(out, "a %4hd,%-*lu,%-+hi", (Int16)0, (Int16)3, 0L, (Int16)-32);
    told("StrPrintF", 159);
    n = StrPrintF(out, "a %-+01d%-+06u", (Int16)-33, (Int16)91);
    told("StrPrintF", 160);
    StrIToA(out, 0L);
    told("StrIToA", 161);
    n = where("BROWN, ", StrStr(kept, " "));
    told("StrStr", 162);
    FntSetFont((FontID)7); fits("lazy-dog, supercalifragilistic  supercalifragilistic, fox ", 146, 58);
    told("FntCharsInWidth", 163);
    StrIToH(out, -227L);
    told("StrIToH", 164);
    FntSetFont((FontID)7); fits("x\011o\011caf\351  -7\011\214\012", 39, 15);
    told("FntCharsInWidth", 165);
    n = DaysInMonth(5, 1953);
    told("DaysInMonth", 166);
    n = DayOfWeek(9, 8, 1999);
    told("DayOfWeek", 167);
    StrCopy(out, "BROWN x\011"); StrNCat(out, "it's, ", 12);
    told("StrNCat", 168);
    DateToAscii(5, 10, 1995, (DateFormatType)2, out);
    told("DateToAscii", 169);
    n = where("o  ", StrStr(kept, "E"));
    told("StrStr", 170);
    n = where("12  it's lazy-dog \306on, ", StrStr(kept, "\351"));
    told("StrStr", 171);
    n = StrPrintF(out, "%-07lx,%10c,%-*Lu,%3X", -7L, 114, (Int16)-4, 339L, (Int16)-74);
    told("StrPrintF", 172);
    FntSetFont((FontID)2); n = FntLineWidth("\306on BROWN\012Quick\011", 5);
    told("FntLineWidth", 173);
    StrCopy(out, "\337 "); StrNCat(out, "Quick ", 11);
    told("StrNCat", 174);
    n = sign(StrCompare("12  ", "Z2  "));
    told("StrCompare", 175);
    dated(0x9EE17BDDUL, 86400L);
    told("TimSecondsToDateTime", 176);
    n = StrPrintF(out, "%% % -*u%+ *c", (Int16)9, (Int16)-21021, (Int16)1, 61);
    told("StrPrintF", 177);
    n = where("", StrStr(kept, "O"));
    told("StrStr", 178);
    StrCopy(out, ""); StrNCat(out, "the\012\311T\311  o, ", 32);
    told("StrNCat", 179);
}

static void part6(void)
{
    n = StrPrintF(out, "a %6d%lX%s%-11c", (Int16)5509, 2147483647L, "caf\351, ", 107);
    told("StrPrintF", 180);
    FntSetFont((FontID)2); n = FntWordWrap("\311T\311\012\311T\311 Quick  lazy-dog \337 ", 63);
    told("FntWordWrap", 181);
    n = sign(StrNCompare("\337\012", "\337z", 10));
    told("StrNCompare", 182);
    dated(0x65E27D5AUL, -86400L);
    told("TimSecondsToDateTime", 183);
    StrCopy(out, "-5"); StrDelocalizeNumber(out, 44, 46);
    told("StrDelocalizeNumber", 184);
    TimeToAscii(14, 53, (TimeFormatType)7, out);
    told("TimeToAscii", 185);
    n = sign(StrCaselessCompare("", ""));
    told("StrCaselessCompare", 186);
    FntSetFont((FontID)2); n = FntCharsWidth("12\012na\357ve the\011", 2);
    told("FntCharsWidth", 187);
    DateToDOWDMFormat(8, 14, 2003, (DateFormatType)12, out);
    told("DateToDOWDMFormat", 188);
    StrToLower(out, "");
    told("StrToLower", 189);
    n = sign(StrCompare("", ""));
    told("StrCompare", 190);
    StrToLower(out, "Quick fox\0111,234.5 ");
    told("StrToLower", 191);
    n = StrPrintF(out, "%+ 4x", (Int16)274);
    told("StrPrintF", 192);
    DateToAscii(8, 18, 1938, (DateFormatType)10, out);
    told("DateToAscii", 193);
    n = sign(StrCompare("\306on Quick Quick, ", "\306on Quick euick, "));
    told("StrCompare", 194);
    StrCopy(out, "1.234,56"); StrDelocalizeNumber(out, 39, 46);
    told("StrDelocalizeNumber", 195);
    n = StrPrintF(out, "%-*u%-3hu%c% 06Lu", (Int16)6, (Int16)-79, (Int16)33, 42, 2147483647L);
    told("StrPrintF", 196);
    n = sign(StrCompare("caf\351 ", "caf\351 "));
    told("StrCompare", 197);
    n = StrPrintF(out, "%% %+ 6X,%+hx,%u", (Int16)45, (Int16)0, (Int16)15686);
    told("StrPrintF", 198);
    dated(0x85C44302UL, -86400L);
    told("TimSecondsToDateTime", 199);
    StrCopy(out, "12 345,6"); StrDelocalizeNumber(out, 44, 46);
    told("StrDelocalizeNumber", 200);
    DateToDOWDMFormat(3, 17, 1908, (DateFormatType)7, out);
    told("DateToDOWDMFormat", 201);
    n = StrAToI("1638097494x");
    told("StrAToI", 202);
    FntSetFont((FontID)1); n = FntWordWrap("fox  \337\01112 caf\351  ", 12);
    told("FntWordWrap", 203);
    StrIToH(out, -840L);
    told("StrIToH", 204);
    FntSetFont((FontID)7); n = FntLineWidth("lazy-dog ", 7);
    told("FntLineWidth", 205);
    StrToLower(out, "A.B \306on\01212 caf\351 \337 ");
    told("StrToLower", 206);
    DateToAscii(10, 19, 2018, (DateFormatType)9, out);
    told("DateToAscii", 207);
    FntSetFont((FontID)0); n = FntWordWrap("na\357ve, caf\351 A.B ", 64);
    told("FntWordWrap", 208);
    StrToLower(out, "na\357ve \311T\311 Quick, x\012");
    told("StrToLower", 209);
}

static void part7(void)
{
    n = StrPrintF(out, "a %06hx,%+s,%+ *c", (Int16)12154, "", (Int16)8, 67);
    told("StrPrintF", 210);
    FntSetFont((FontID)1); n = FntCharsWidth("lazy-dog o, na\357ve Quick lazy-dog ", 32);
    told("FntCharsWidth", 211);
    StrCopy(out, "1,234.56"); StrLocalizeNumber(out, 39, 46);
    told("StrLocalizeNumber", 212);
    n = StrAToI("2147483647x");
    told("StrAToI", 213);
    StrCopy(out, "12 345,6"); StrDelocalizeNumber(out, 39, 46);
    told("StrDelocalizeNumber", 214);
    n = sign(StrNCompare("x\011lazy-dog\012caf\351\012supercalifragilistic\011supercalifragilistic\011", "x\011lazy-dog\012caf\351\012supercalifragilistic\011supercalifragilistic\011", 5));
    told("StrNCompare", 215);
    n = sign(StrCompare("\214 lazy-dog\011", "\214 lazy-doe\011"));
    told("StrCompare", 216);
    FntSetFont((FontID)7); n = FntCharsWidth("Quick  supercalifragilistic  na\357ve\011", 18);
    told("FntCharsWidth", 217);
    StrCopy(out, ""); StrNCat(out, "the, 12 ", 10);
    told("StrNCat", 218);
    n = StrPrintF(out, "a %5hd %-+06hX %+ *x", (Int16)0, (Int16)-5001, (Int16)11, (Int16)79);
    told("StrPrintF", 219);
    n = StrPrintF(out, "a %-+8u,%*lx,%2c,%5s", (Int16)0, (Int16)7, 7L, 101, "-7 lazy-dog ");
    told("StrPrintF", 220);
    TimeToAscii(14, 7, (TimeFormatType)2, out);
    told("TimeToAscii", 221);
    StrCopy(out, "1.2.3"); StrLocalizeNumber(out, 44, 46);
    told("StrLocalizeNumber", 222);
    n = DayOfMonth(4, 17, 1943);
    told("DayOfMonth", 223);
    FntSetFont((FontID)7); n = FntWordWrap("x\011\311T\311 lazy-dog\012A.B\012Quick  ", 89);
    told("FntWordWrap", 224);
    StrIToA(out, 0L);
    told("StrIToA", 225);
    n = StrPrintF(out, "a %-*Ld", (Int16)10, 1L);
    told("StrPrintF", 226);
    dated(0x6510F743UL, 6644371L);
    told("TimSecondsToDateTime", 227);
    TimeToAscii(3, 7, (TimeFormatType)5, out);
    told("TimeToAscii", 228);
    StrNCopy(out, "\306on -7\012", 7);
    told("StrNCopy", 229);
    StrNCopy(out, "\337\012\306on A.B\011\337, ", 32);
    told("StrNCopy", 230);
    DateToDOWDMFormat(1, 7, 1965, (DateFormatType)6, out);
    told("DateToDOWDMFormat", 231);
    n = DayOfMonth(7, 27, 1927);
    told("DayOfMonth", 232);
    n = sign(StrCaselessCompare("1,234.5, caf\351  1,234.5, ", "1,234.5,Zcaf\351  1,234.5, "));
    told("StrCaselessCompare", 233);
    TimeToAscii(19, 21, (TimeFormatType)8, out);
    told("TimeToAscii", 234);
    n = StrPrintF(out, "a %+2lX % -lu %-6u", -592L, -440L, (Int16)0);
    told("StrPrintF", 235);
    StrIToH(out, 550L);
    told("StrIToH", 236);
    n = StrPrintF(out, "%% % -*d %+ ld %+c", (Int16)-4, (Int16)0, 0L, 44);
    told("StrPrintF", 237);
    n = sign(StrNCompare("lazy-dog\012\214\01112 12, ", "lazy-dog\012", 2));
    told("StrNCompare", 238);
    StrCopy(out, "caf\351\012na\357ve, "); StrNCat(out, "\214 A.B\011", 36);
    told("StrNCat", 239);
}

static void part8(void)
{
    FntSetFont((FontID)7); n = FntLineWidth("-7 \337\011x o  ", 2);
    told("FntLineWidth", 240);
    n = sign(StrCaselessCompare("BROWN caf\351\012Quick  \214 fox, ", "BROWN "));
    told("StrCaselessCompare", 241);
    FntSetFont((FontID)1); fits("lazy-dog\011lazy-dog x\011", 69, 20);
    told("FntCharsInWidth", 242);
    dated(0x2F1C31D0UL, 4337244L);
    told("TimSecondsToDateTime", 243);
    FntSetFont((FontID)7); n = FntCharsWidth("", 0);
    told("FntCharsWidth", 244);
    FntSetFont((FontID)1); fits("12  ", 10, 4);
    told("FntCharsInWidth", 245);
    DateToDOWDMFormat(6, 10, 1978, (DateFormatType)0, out);
    told("DateToDOWDMFormat", 246);
    n = sign(StrNCompare("1,234.5\012o, ", "1,234.\351\012o, ", 5));
    told("StrNCompare", 247);
    FntSetFont((FontID)1); n = FntWordWrap("1,234.5  ", 91);
    told("FntWordWrap", 248);
    FntSetFont((FontID)1); fits("it's  caf\351 it's Quick\011\306on, ", 36, 27);
    told("FntCharsInWidth", 249);
    n = adjusted(1909, 4, 26, -1L);
    told("DateAdjust", 250);
    n = DayOfWeek(9, 9, 1960);
    told("DayOfWeek", 251);
    n = StrPrintF(out, "a %+ 11i %-+09x %+5hx", (Int16)0, (Int16)-25878, (Int16)61);
    told("StrPrintF", 252);
    n = StrAToI("+8");
    told("StrAToI", 253);
    StrNCopy(out, "o lazy-dog, -7 ", 3);
    told("StrNCopy", 254);
    FntSetFont((FontID)2); n = FntWordWrap("A.B, fox  \337, ", 30);
    told("FntWordWrap", 255);
    n = sign(StrNCaselessCompare("", "", 3));
    told("StrNCaselessCompare", 256);
    TimeToAscii(4, 48, (TimeFormatType)8, out);
    told("TimeToAscii", 257);
    n = sign(StrNCompare("", "", 9));
    told("StrNCompare", 258);
    n = where("x \337, 12\012", StrChr(kept, 120));
    told("StrChr", 259);
    n = sign(StrCompare("", ""));
    told("StrCompare", 260);
    StrToLower(out, "the\011o 1,234.5 -7\011");
    told("StrToLower", 261);
    n = StrAToI(" 1765373564.9");
    told("StrAToI", 262);
    n = DayOfWeek(8, 4, 1949);
    told("DayOfWeek", 263);
    n = sign(StrCompare("-7\012\337 BROWN\011", "-7\012\337 BROWN\011"));
    told("StrCompare", 264);
    n = StrPrintF(out, "%% %5s %11ld", "", 2147483647L);
    told("StrPrintF", 265);
    StrNCopy(out, "\214 lazy-dog\011supercalifragilistic\011", 26);
    told("StrNCopy", 266);
    dated(0xC9A621D5UL, -3988354L);
    told("TimSecondsToDateTime", 267);
    StrIToH(out, 0L);
    told("StrIToH", 268);
    DateToDOWDMFormat(2, 22, 1998, (DateFormatType)2, out);
    told("DateToDOWDMFormat", 269);
}

static void part9(void)
{
    n = sign(StrNCompare("A.B\011", "A.B\011", 7));
    told("StrNCompare", 270);
    StrCopy(out, "1.2.3"); StrLocalizeNumber(out, 32, 44);
    told("StrLocalizeNumber", 271);
    FntSetFont((FontID)2); n = FntCharsWidth("\311T\311, the 12 fox, ", 0);
    told("FntCharsWidth", 272);
    StrNCopy(out, "\337\012\306on it's\012x Quick ", 12);
    told("StrNCopy", 273);
    n = DayOfMonth(2, 10, 1965);
    told("DayOfMonth", 274);
    FntSetFont((FontID)2); n = FntCharsWidth("BROWN\011A.B  ", 10);
    told("FntCharsWidth", 275);
    StrCopy(out, ""); StrNCat(out, "", 29);
    told("StrNCat", 276);
    StrToLower(out, "");
    told("StrToLower", 277);
    n = sign(StrCaselessCompare("", ""));
    told("StrCaselessCompare", 278);
    dated(0x814B20C4UL, -86400L);
    told("TimSecondsToDateTime", 279);
    StrCopy(out, ""); StrNCat(out, "Quick 1,234.5\011the ", 22);
    told("StrNCat", 280);
    n = sign(StrCaselessCompare("supercalifragilistic  \306on  fox, ", "supercalifragilistic  Zon  fox, "));
    told("StrCaselessCompare", 281);
    n = StrAToI("0.9");
    told("StrAToI", 282);
    n = StrPrintF(out, "% -12lx", 0L);
    told("StrPrintF", 283);
    StrToLower(out, "12, 12 ");
    told("StrToLower", 284);
    FntSetFont((FontID)2); n = FntWordWrap("\311T\311 ", 116);
    told("FntWordWrap", 285);
    n = where("", StrStr(kept, "BR"));
    told("StrStr", 286);
    n = sign(StrNCaselessCompare("supercalifragilistic -7\012", "supercalifragilistic z7\012", 4));
    told("StrNCaselessCompare", 287);
    dated(0xFB9A6635UL, 0L);
    told("TimSecondsToDateTime", 288);
    FntSetFont((FontID)0); n = FntWordWrap("\311T\311\0121,234.5\011x\011Quick ", 12);
    told("FntWordWrap", 289);
    n = StrAToI("0.9");
    told("StrAToI", 290);
    n = sign(StrCaselessCompare("\337\011\337 ", "\337\011"));
    told("StrCaselessCompare", 291);
    StrNCopy(out, "na\357ve, BROWN\012supercalifragilistic\012", 27);
    told("StrNCopy", 292);
    StrCopy(out, ""); StrNCat(out, "\214 lazy-dog ", 28);
    told("StrNCat", 293);
    StrIToA(out, 2147483647L);
    told("StrIToA", 294);
    StrCopy(out, "1,234.56"); StrLocalizeNumber(out, 46, 44);
    told("StrLocalizeNumber", 295);
    n = StrPrintF(out, "a % -10lX %x %-+li % -06u", 2147483647L, (Int16)28021, 150186270L, (Int16)0);
    told("StrPrintF", 296);
    StrCopy(out, "1,234.56"); StrLocalizeNumber(out, 44, 46);
    told("StrLocalizeNumber", 297);
    n = sign(StrNCaselessCompare("", "", 6));
    told("StrNCaselessCompare", 298);
    FntSetFont((FontID)0); fits("fox, ", 130, 5);
    told("FntCharsInWidth", 299);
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
