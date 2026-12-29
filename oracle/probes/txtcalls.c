/*
 * 300 calls of the string, font and date managers with arguments made in a
 * pseudo-random order, seed 2: strings of letters, digits, spaces,
 * tabs, linefeeds and accented letters compared, copied, sought and
 * measured in every font, numbers written and read, and dates and times
 * reckoned and written; each call and what it answers.
 */

#include "probe.h"

static UInt32 seed = 2UL;

static UInt16 any(UInt16 below)
{
    seed = seed * 1103515245UL + 12345;
    return (UInt16)((seed >> 16) % below);
}

static Char *next(Char *p, Int32 value)
{
    p = probeNumber(p, value);
    *p++ = ' ';
    *p = 0;
    return p;
}

static UInt32 large(void)
{
    UInt32 high = any(0x8000), low = any(0x8000);

    return ((high << 17) ^ (low << 2)) >> any(31);
}

/* A string of up to `most` characters, few of them different. */
static void text(Char *to, UInt16 most)
{
    static const Char few[] = "aAbBeE  sS1290-.,\t\nzZ\xE9\xC9\xE4\xDF\xF1WiilLm";
    UInt16 n = any(most + 1);

    while (n--)
        *to++ = few[any(sizeof few - 1)];
    *to = 0;
}

static Char *hex(Char *p, const Char *s)
{
    p = probeHex(p, (const UInt8 *)s, StrLen(s) + 1);
    *p++ = ' ';
    *p = 0;
    return p;
}

static Int16 sign(Int16 value)
{
    return value < 0 ? -1 : value > 0;
}

UInt32 PilotMain(UInt16 cmd, void *params, UInt16 flags)
{
    static Char a[80], b[40], c[160], args[300];
    UInt16 step;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    for (step = 0; step < 300; step++) {
        UInt16 call = any(34), n = any(24), at, width;
        Int32 number = (Int32)large() * (any(2) ? 1 : -1);
        const Char *name;
        Char *p, *found;
        DateTimeType when;
        DateType date;
        Boolean fits;

        text(a, 24);
        text(b, call == 4 || call == 5 ? 3 : 10);
        FntSetFont((FontID)any(7));
        if (FntGetFont() > 2 && FntGetFont() < 7 && call >= 14 && call < 20)
            FntSetFont(stdFont);
        MemSet(c, sizeof c, '#');
        c[60] = 0;
        MemSet(&when, sizeof when, 0);
        when.year = 1904 + any(128);
        when.month = 1 + any(12);
        when.day = 1 + any(28);
        when.hour = any(24);
        when.minute = any(60);
        when.second = any(60);
        date.year = when.year - 1904;
        date.month = when.month;
        date.day = when.day;
        p = hex(args, a);
        p = hex(p, b);
        p = next(p, number);
        p = next(p, n);
        p = next(p, FntGetFont());
        p = probeResult;
        *p = 0;
        switch (call) {
        case 0:
            name = "StrCompare";
            p = next(p, sign(StrCompare(a, b)));
            break;
        case 1:
            name = "StrCaselessCompare";
            StrCopy(c, a);
            c[any(StrLen(a) + 1)] ^= 0x20;
            c[24] = 0;
            p = next(p, sign(StrCaselessCompare(a, c)));
            p = hex(p, c);
            break;
        case 2:
            name = "StrNCompare";
            p = next(p, sign(StrNCompare(a, b, n % 6)));
            break;
        case 3:
            name = "StrNCaselessCompare";
            p = next(p, sign(StrNCaselessCompare(a, b, n % 6)));
            break;
        case 4:
        case 5:
            name = "StrStr";
            found = StrStr(a, b);
            p = next(p, found ? found - a : -1);
            break;
        case 6:
            name = "StrChr";
            found = StrChr(a, (WChar)(UInt8)b[0]);
            p = next(p, found ? found - a : -1);
            break;
        case 7:
            name = "StrNCopy";
            StrNCopy(c, a, n);
            p = probeHex(p, (UInt8 *)c, 30);
            break;
        case 8:
            name = "StrNCat";
            StrCopy(c, b);
            StrNCat(c, a, n + 1);
            p = probeHex(p, (UInt8 *)c, 40);
            break;
        case 9:
            name = "StrToLower";
            StrToLower(c, a);
            p = hex(p, c);
            break;
        case 10:
            name = "StrIToA";
            StrIToA(c, number);
            p = hex(p, c);
            break;
        case 11:
            name = "StrIToH";
            StrIToH(c, number);
            p = hex(p, c);
            break;
        case 12:
            name = "StrAToI";
            if (n & 1) {
                StrIToA(c, number);
                StrCat(c, b);
            } else {
                StrCopy(c, b);
            }
            p = hex(p, c);
            p = next(p, StrAToI(c));
            break;
        case 13:
            name = "StrLocalizeNumber";
            StrIToA(c, number);
            StrCat(c, ",123.5");
            StrLocalizeNumber(c, n & 1 ? '.' : ' ', n & 2 ? ',' : '\'');
            p = hex(p, c);
            StrDelocalizeNumber(c, n & 1 ? '.' : ' ', n & 2 ? ',' : '\'');
            p = hex(p, c);
            break;
        case 14:
            name = "FntCharsWidth";
            p = next(p, FntCharsWidth(a, StrLen(a)));
            p = next(p, FntLineWidth(a, StrLen(a)));
            break;
        case 15:
        case 16:
            name = "FntCharsInWidth";
            {
                Int16 wide = 5 * n, length = StrLen(a);

                FntCharsInWidth(a, &wide, &length, &fits);
                p = next(p, wide);
                p = next(p, length);
                p = next(p, fits);
            }
            break;
        case 17:
        case 18:
            name = "FntWordWrap";
            StrCopy(c, a);
            StrCat(c, b);
            StrCat(c, a);
            p = next(p, FntWordWrap(c, 20 + 6 * n));
            break;
        case 19:
            name = "FntWordWrapReverseNLines";
            StrCopy(c, a);
            StrCat(c, b);
            StrCat(c, a);
            at = StrLen(c);
            width = 1 + n % 5;
            FntWordWrapReverseNLines(c, 30 + 6 * n, &width, &at);
            p = next(p, width);
            p = next(p, at);
            break;
        case 20:
            name = "FntCharWidth";
            p = next(p, FntCharWidth(a[0]));
            p = next(p, FntLineHeight());
            p = next(p, FntBaseLine());
            p = next(p, FntDescenderHeight());
            p = next(p, FntAverageCharWidth());
            break;
        case 21:
            name = "TimDateTimeToSeconds";
            p = next(p, TimDateTimeToSeconds(&when));
            p = next(p, DateToDays(date));
            break;
        case 22:
            name = "TimSecondsToDateTime";
            TimSecondsToDateTime((UInt32)number, &when);
            p = probeHex(p, (UInt8 *)&when, sizeof when);
            break;
        case 23:
        case 24:
            name = "TimAdjust";
            TimAdjust(&when, number / 40);
            p = probeHex(p, (UInt8 *)&when, sizeof when);
            break;
        case 25:
            name = "DayOfWeek";
            p = next(p, DayOfWeek(when.month, when.day, when.year));
            p = next(p, DaysInMonth(when.month, when.year));
            p = next(p, DayOfMonth(when.month, when.day, when.year));
            break;
        case 26:
            name = "DateDaysToDate";
            DateDaysToDate((UInt32)number % 46000, &date);
            p = probeHex(p, (UInt8 *)&date, 2);
            break;
        case 27:
            name = "DateAdjust";
            p = probeHex(p, (UInt8 *)&date, 2);
            *p++ = ' ';
            DateAdjust(&date, number % 400);
            p = probeHex(p, (UInt8 *)&date, 2);
            break;
        case 28:
            name = "DateSecondsToDate";
            DateSecondsToDate((UInt32)number, &date);
            p = probeHex(p, (UInt8 *)&date, 2);
            break;
        case 29:
            name = "DateToAscii";
            DateToAscii(when.month, when.day, when.year, (DateFormatType)(n % 13), c);
            p = hex(p, c);
            break;
        case 30:
            name = "DateToDOWDMFormat";
            DateToDOWDMFormat(when.month, when.day, when.year, (DateFormatType)(n % 13), c);
            p = hex(p, c);
            break;
        case 31:
            name = "TimeToAscii";
            TimeToAscii(when.hour, when.minute, (TimeFormatType)(n % 9), c);
            p = hex(p, c);
            break;
        case 32:
            name = "StrPrintF";
            StrPrintF(c, "%d|%5d|%05u|%x|%ld|%lx|%s|%c|%%", (Int16)number, n, n, (Int16)number, number, number, b, 'q');
            p = hex(p, c);
            break;
        default:
            name = "Crc16CalcBlock";
            p = next(p, Crc16CalcBlock(a, StrLen(a), n));
        }
        *p = 0;
        FntSetFont(stdFont);
        probe(name, args, probeResult);
    }
    probeEnd();
    return 0;
}
