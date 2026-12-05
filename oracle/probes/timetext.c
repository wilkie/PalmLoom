/*
 * TimeToAscii in each time format, of hours and minutes either side of
 * noon and midnight; and DateToAscii in each date format, of dates with
 * days and months of one digit and two, and years either side of 2000, in each
 * format 3.0 has.
 */

#include "probe.h"

static const UInt8 hours[] = {0, 1, 9, 11, 12, 13, 23};
static const UInt8 minutes[] = {0, 5, 30};
static const UInt16 dates[][3] = {{1, 1, 1998}, {12, 25, 2008}, {2, 3, 1904}, {10, 9, 2031}};

static Char *put(Char *p, const Char *text)
{
    while (*text)
        *p++ = *text++;
    *p = 0;
    return p;
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 f, i, j;
    Char args[40], text[timeStringLength + dateStringLength + 40];
    Char *p;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    for (f = 0; f <= 8; f++)
        for (i = 0; i < sizeof hours; i++)
            for (j = 0; j < sizeof minutes; j++) {
                MemSet(text, sizeof text, 0);
                TimeToAscii(hours[i], minutes[j], (TimeFormatType)f, text);
                p = put(args, "format ");
                p = probeNumber(p, f);
                *p++ = ' ';
                p = probeNumber(p, hours[i]);
                *p++ = ':';
                probeNumber(p, minutes[j]);
                probe("time", args, text);
            }
    /* 15, dfMYMedNoPost, is not 3.0's: the debug ROM fills the string
       with 0xFE. */
    for (f = 0; f <= 14; f++)
        for (i = 0; i < 4; i++) {
            MemSet(text, sizeof text, 0);
            DateToAscii(dates[i][0], dates[i][1], dates[i][2], (DateFormatType)f, text);
            p = put(args, "format ");
            p = probeNumber(p, f);
            *p++ = ' ';
            p = probeNumber(p, dates[i][2]);
            *p++ = '-';
            p = probeNumber(p, dates[i][0]);
            *p++ = '-';
            probeNumber(p, dates[i][1]);
            probe("date", args, text);
        }

    probeEnd();
    return 0;
}
