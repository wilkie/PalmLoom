/*
 * What a few calls answer of arguments seldom given, each taken from
 * documentation or a neighbour's case before.
 *
 * * `prefs`: PrefGetAppPreferences of a preference of ten bytes: with
 *   room for four, ten and twenty, none, and nil given with none; what is
 *   answered, the size after, and how many of twenty bytes were written.
 * * `strings`: SysFormPointerArrayToStrings of three strings, the second
 *   empty: the handle's size, and where each pointer is from the first.
 * * `font`: FntSetFont of 7, 8, 100, 127, 128 and 255, and FntGetFont
 *   after; text in 128 with none defined; and, 133 defined, which of 131
 *   to 134 can be set.
 * * `frames`: 3D frames one to three wide, square and round, with a shadow
 *   and without: WinGetFramesRectangle, and the picture each makes.
 */

#define ALLOW_ACCESS_TO_INTERNALS_OF_WINDOWS
#include "probe.h"
#include "picture.h"

static UInt16 font[] = {
    0x9000, 'A', 'D', 6, 0, 0, 6, 7, 25, 6, 1, 0, 2,
    /* The image: 17 columns, two words a row, 7 rows. */
    0xF94E, 0x0000,
    0x8952, 0x8000,
    0x8B62, 0x0000,
    0xF942, 0x0000,
    0x8B62, 0x0000,
    0x8952, 0x8000,
    0x894E, 0x0000,
    /* Where each glyph begins in the image: A, B, C, D, missing, end. */
    0, 5, 9, 12, 12, 17,
    /* Offset and width: A 5, B 6, C 3, D none, missing 5, end. */
    0x0005, 0x0006, 0x0003, 0xFFFF, 0x0005, 0xFFFF
};

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void prefs(const Char *args, UInt16 room, Boolean nil)
{
    UInt8 bytes[20];
    UInt16 size = room, i, written = 0;
    Int16 version;

    MemSet(bytes, sizeof bytes, 0xEE);
    version = PrefGetAppPreferences('PrOd', 3, nil ? 0 : bytes, &size, true);
    for (i = 0; i < sizeof bytes; i++)
        written += bytes[i] != 0xEE;
    number("prefs version", args, version);
    number("prefs size", args, size);
    number("prefs written", args, written);
}

static void frame(const Char *args, UInt16 corner, UInt16 width, UInt16 shadow)
{
    FrameBitsType bits;
    RectangleType r, out;
    Char *p = probeResult;

    bits.word = 0;
    bits.bits.cornerDiam = corner;
    bits.bits.width = width;
    bits.bits.shadowWidth = shadow;
    bits.bits.threeD = 1;
    RctSetRectangle(&r, 30, 30, 40, 24);
    WinGetFramesRectangle(bits.word, &r, &out);
    p = probeNumber(p, out.topLeft.x);
    *p++ = ' ';
    p = probeNumber(p, out.topLeft.y);
    *p++ = ' ';
    p = probeNumber(p, out.extent.x);
    *p++ = ' ';
    probeNumber(p, out.extent.y);
    probe("frame's rectangle", args, probeResult);
    WinEraseWindow();
    WinDrawRectangleFrame(bits.word, &r);
    picture(args);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static UInt8 ten[10] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 };
    static const UInt8 fonts[] = { 7, 8, 100, 127, 128, 255 };
    static Char list[] = "one\0\0three";
    MemHandle h;
    Char **at;
    UInt16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    PrefSetAppPreferences('PrOd', 3, 7, ten, sizeof ten, true);
    prefs("room for four", 4, false);
    prefs("room for ten", 10, false);
    prefs("room for twenty", 20, false);
    prefs("no room", 0, false);
    prefs("nil, none", 0, true);

    h = SysFormPointerArrayToStrings(list, 3);
    number("strings", "size", h ? MemHandleSize(h) : -1);
    if (h) {
        at = (Char **) MemHandleLock(h);
        number("strings", "first", at[0] - list);
        number("strings", "second", at[1] - list);
        number("strings", "third", at[2] - list);
        MemHandleUnlock(h);
        MemHandleFree(h);
    }

    for (i = 0; i < sizeof fonts; i++) {
        Char *p = probeArgs;

        probeNumber(p, fonts[i]);
        number("FntSetFont", p, FntSetFont((FontID) fonts[i]));
        number("FntGetFont", p, FntGetFont());
        FntSetFont(stdFont);
    }

    FntSetFont(boldFont);
    number("FntSetFont", "8, bold set", FntSetFont((FontID) 8));
    number("FntGetFont", "8, bold set", FntGetFont());
    WinEraseWindow();
    FntSetFont((FontID) 128);
    number("height", "128, none defined", FntCharHeight());
    number("width", "128, none defined", FntCharsWidth("Hello", 5));
    WinDrawChars("Hello", 5, 10, 10);
    picture("128, none defined");
    number("defined", "133", FntDefineFont((FontID) 133, (FontPtr) font));
    for (i = 131; i < 135; i++) {
        Char *p = probeArgs;

        FntSetFont(stdFont);
        probeNumber(p, i);
        FntSetFont((FontID) i);
        number("defined, then set", p, FntGetFont());
    }
    FntSetFont(stdFont);

    frame("3D 1", 0, 1, 0);
    frame("3D 2", 0, 2, 0);
    frame("3D 3", 0, 3, 0);
    frame("3D 1, shadow 1", 0, 1, 1);
    frame("3D 2, shadow 1", 0, 2, 1);
    frame("3D 1, round 4", 4, 1, 0);
    frame("3D 2, round 4", 4, 2, 0);
    frame("3D 2, round 7, shadow 2", 7, 2, 2);
    probeEnd();
    return 0;
}
