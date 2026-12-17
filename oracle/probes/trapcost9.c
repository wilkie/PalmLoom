/*
 * As trapcost, of what Tank! calls: FtrGet of the system's version,
 * PrefGetPreference of the time format, PrefSetAppPreferencesV10 of 8
 * bytes, DmOpenDatabaseByTypeCreator with DmCloseDatabase of a database
 * of the probe's own; and
 * WinCopyRectangle of a rectangle larger than its window, 176 square from
 * windows of 16 and 32 square, beside 16 and 32 square from the same, to
 * the display at its corner and part off it.
 */

#include "probe.h"

static UInt32 before;

static void start(void)
{
    before = TimGetTicks();
    while (TimGetTicks() == before)
        ;
    before = TimGetTicks();
}

static void report(const Char *name)
{
    probeNumber(probeResult, (Int32)(TimGetTicks() - before));
    probe("ticks", name, probeResult);
}

static void copies(const Char *name, WinHandle from, Coord size, Coord x, Coord y, Int16 n)
{
    RectangleType r;
    WinHandle display = WinGetDisplayWindow();
    Int16 i;

    RctSetRectangle(&r, 0, 0, size, size);
    start();
    for (i = 0; i < n; i++)
        WinCopyRectangle(from, display, &r, x, y, winPaint);
    report(name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt32 value;
    UInt8 bytes[8];
    WinHandle small, large;
    DmOpenRef ref;
    UInt16 error;
    Int16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    start();
    for (i = 0; i < 1000; i++)
        FtrGet(sysFtrCreator, sysFtrNumROMVersion, &value);
    report("FtrGet, 1,000");
    start();
    for (i = 0; i < 100; i++)
        PrefGetPreference(prefTimeFormat);
    report("PrefGetPreference, 100");
    MemSet(bytes, sizeof(bytes), 7);
    start();
    for (i = 0; i < 50; i++)
        PrefSetAppPreferencesV10('PLtc', 1, bytes, sizeof(bytes));
    report("PrefSetAppPreferencesV10 of 8 bytes, 50");
    DmCreateDatabase(0, "trapcost9 data", 'PLtc', 'DATA', false);
    start();
    for (i = 0; i < 100; i++) {
        ref = DmOpenDatabaseByTypeCreator('DATA', 'PLtc', dmModeReadOnly);
        if (ref)
            DmCloseDatabase(ref);
    }
    report("DmOpenDatabaseByTypeCreator and DmCloseDatabase, 100");
    DmDeleteDatabase(0, DmFindDatabase(0, "trapcost9 data"));
    small = WinCreateOffscreenWindow(16, 16, screenFormat, &error);
    large = WinCreateOffscreenWindow(32, 32, screenFormat, &error);
    copies("16 square of 16, at 0 0, 1,000", small, 16, 0, 0, 1000);
    copies("176 square of 16, at 0 0, 1,000", small, 176, 0, 0, 1000);
    copies("176 square of 16, at 150 150, 1,000", small, 176, 150, 150, 1000);
    copies("32 square of 32, at 0 0, 1,000", large, 32, 0, 0, 1000);
    copies("176 square of 32, at 0 0, 1,000", large, 176, 0, 0, 1000);
    copies("176 square of 32, at 3 0, 1,000", large, 176, 3, 0, 1000);
    copies("16 square of 16, at 3 0, 1,000", small, 16, 3, 0, 1000);
    WinDeleteWindow(small, false);
    WinDeleteWindow(large, false);
    probeEnd();
    return 0;
}
