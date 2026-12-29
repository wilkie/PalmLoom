/*
 * Small calls at their edges: DateToAscii and DateToDOWDMFormat of months
 * and days there are none of, in the formats of numbers alone; DateToDays
 * of months 13 to 15 and none; TimAdjust to the last second and past it;
 * StrPrintF's width below nought and its %ls; WinClipRectangle of negative
 * sizes, cut at each side; FtrSet of a feature the ROM has;
 * DmGetDatabase past the last; and SysCreateDataBaseList finding none.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void date(UInt8 month, UInt8 day, UInt16 year)
{
    Char args[32], text[40], *p;
    UInt8 format;

    for (format = 0; format < 13; format++) {
        if (format >= 7 && format < 12)
            continue;
        p = probeNumber(args, month);
        *p++ = '/';
        p = probeNumber(p, day);
        *p++ = '/';
        p = probeNumber(p, year);
        *p++ = ' ';
        probeNumber(p, format);
        DateToAscii(month, day, year, format, text);
        probe("DateToAscii", args, text);
    }
}

static void adjust(const Char *name, Int16 year, Int16 month, Int16 day, Int32 by)
{
    DateTimeType t;
    Char *p;

    MemSet(&t, sizeof t, 0);
    t.year = year;
    t.month = month;
    t.day = day;
    t.hour = 23;
    t.minute = 59;
    t.second = 50;
    TimAdjust(&t, by);
    p = probeNumber(probeResult, t.year);
    *p++ = ' ';
    p = probeNumber(p, t.month);
    *p++ = ' ';
    p = probeNumber(p, t.day);
    *p++ = ' ';
    p = probeNumber(p, t.hour);
    *p++ = ' ';
    p = probeNumber(p, t.minute);
    *p++ = ' ';
    p = probeNumber(p, t.second);
    *p++ = ' ';
    probeNumber(p, t.weekDay);
    probe("TimAdjust", name, probeResult);
}

static void clip(Int16 x, Int16 y, Int16 w, Int16 h)
{
    RectangleType r;
    Char args[32], *p;

    p = probeNumber(args, x);
    *p++ = ' ';
    p = probeNumber(p, y);
    *p++ = ' ';
    p = probeNumber(p, w);
    *p++ = ' ';
    probeNumber(p, h);
    RctSetRectangle(&r, x, y, w, h);
    WinClipRectangle(&r);
    p = probeNumber(probeResult, r.topLeft.x);
    *p++ = ' ';
    p = probeNumber(p, r.topLeft.y);
    *p++ = ' ';
    p = probeNumber(p, r.extent.x);
    *p++ = ' ';
    probeNumber(p, r.extent.y);
    probe("WinClipRectangle", args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const Int16 places[5] = {-5, 25, 60, 95, 105};
    static const Int16 lengths[4] = {-50, -8, 0, 12};
    Char text[60];
    RectangleType r;
    UInt16 i, k, count;
    UInt32 value;
    MemHandle list;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    date(0, 5, 1998);
    date(13, 5, 1998);
    date(5, 0, 1998);
    date(5, 45, 1998);
    date(255, 123, 1998);
    for (i = 0; i < 16; i += i ? 1 : 12) {
        DateType d;

        for (k = 94; k < 98; k++) {
            Char args[16], *p;

            *(UInt16 *)&d = (UInt16)(k << 9 | i << 5 | 3);
            p = probeNumber(args, k);
            *p++ = ' ';
            probeNumber(p, i);
            number("DateToDays", args, (Int32)DateToDays(d));
        }
    }
    adjust("the last day", 2031, 12, 31, 5);
    adjust("the last day, ten", 2031, 12, 31, 10);
    adjust("the last day, eleven", 2031, 12, 31, 11);
    adjust("past the last", 2031, 12, 31, 86400L);
    adjust("round again", 2031, 12, 31, 300000000L);
    adjust("back past the first", 1904, 1, 2, -200000L);

    StrPrintF(text, "[%*d]", -6, 42);
    probe("StrPrintF", "%*d, -6", text);
    StrPrintF(text, "[%*d]", 6, 42);
    probe("StrPrintF", "%*d, 6", text);
    StrPrintF(text, "[%-*d]", -6, 42);
    probe("StrPrintF", "%-*d, -6", text);
    StrPrintF(text, "[%ls]", "long");
    probe("StrPrintF", "%ls", text);
    StrPrintF(text, "[%6ls]", "long");
    probe("StrPrintF", "%6ls", text);

    RctSetRectangle(&r, 20, 30, 80, 70);
    WinSetClip(&r);
    for (i = 0; i < 5; i++)
        for (k = 0; k < 4; k++) {
            clip(places[i], 50, lengths[k], 10);
            clip(50, places[i], 10, lengths[k]);
        }
    clip(-5, -5, -8, -8);
    clip(120, 120, -50, -50);
    WinResetClip();

    value = 0;
    FtrGet(sysFtrCreator, sysFtrNumROMVersion, &value);
    number("FtrGet", "the ROM's version", (Int32)value);
    number("FtrSet", "the ROM's version", FtrSet(sysFtrCreator, sysFtrNumROMVersion, 0x1234));
    FtrGet(sysFtrCreator, sysFtrNumROMVersion, &value);
    number("FtrGet", "the ROM's version, set", (Int32)value);
    number("FtrUnregister", "the ROM's version, set",
        FtrUnregister(sysFtrCreator, sysFtrNumROMVersion));
    value = 0;
    number("FtrGet", "unregistered", FtrGet(sysFtrCreator, sysFtrNumROMVersion, &value));
    number("the ROM's version", "unregistered", (Int32)value);

    number("DmGetDatabase", "past the last", DmGetDatabase(0, DmNumDatabases(0)) != 0);
    number("DmGetDatabase", "far past", DmGetDatabase(0, 5000) != 0);

    count = 77;
    list = (MemHandle)1;
    number("SysCreateDataBaseList", "none", SysCreateDataBaseList('none', 0, &count, &list, false));
    number("count", "none", count);
    number("the list", "none", list == (MemHandle)1 ? 1 : list ? 2 : 0);
    count = 77;
    list = (MemHandle)1;
    number("SysCreateDataBaseList", "none, looked up",
        SysCreateDataBaseList('none', 0, &count, &list, true));
    number("count", "none, looked up", count);
    number("the list", "none, looked up", list == (MemHandle)1 ? 1 : list ? 2 : 0);

    probeEnd();
    return 0;
}
