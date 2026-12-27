/*
 * Text at the very edge of the clip: the display's clip set to 20,30 100
 * by 50, and "WWW" drawn by WinDrawInvertedChars, whose ground is black,
 * showing two columns or rows, one, or none of itself past each of the
 * clip's edges, each pictured; the same by WinDrawChars, WinInvertChars
 * and WinEraseChars on black where one column shows on the left, and one
 * on the right.
 */

#include "probe.h"
#include "picture.h"

static const Char text[] = "WWW";

/* Where the text is put, so that it shows `shown` columns or rows. */
static void put(const Char *side, Int16 shown, Int16 x, Int16 y)
{
    Char name[32];

    StrCopy(name, side);
    StrCat(name, ", ");
    probeNumber(name + StrLen(name), shown);
    WinEraseWindow();
    WinDrawInvertedChars(text, 3, x, y);
    picture(name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    RectangleType clip;
    Int16 shown, wide, tall;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    pictureOpen();
    wide = FntCharsWidth(text, 3);
    tall = FntLineHeight();
    RctSetRectangle(&clip, 20, 30, 100, 50);
    WinSetClip(&clip);
    for (shown = 2; shown >= 0; shown--) {
        put("left", shown, 20 - wide + shown, 50);
        put("right", shown, 120 - shown, 50);
        put("top", shown, 50, 30 - tall + shown);
        put("bottom", shown, 50, 80 - shown);
    }
    /* Past an edge across, and one row or column showing the other way. */
    put("left cut, right column", 1, 119, 30 - tall + 1);
    WinEraseWindow();
    WinDrawChars(text, 3, 20 - wide + 1, 50);
    WinDrawChars(text, 3, 119, 50);
    picture("drawn, 1 each side");
    WinInvertChars(text, 3, 20 - wide + 1, 50);
    WinInvertChars(text, 3, 119, 50);
    picture("inverted, 1 each side");
    WinDrawRectangle(&clip, 0);
    WinEraseChars(text, 3, 20 - wide + 1, 50);
    WinEraseChars(text, 3, 119, 50);
    picture("erased, 1 each side");
    WinDrawChars(text, 3, 20 - wide + 1, 50);
    WinDrawChars(text, 3, 119, 50);
    picture("drawn on black, 1 each side");
    WinResetClip();

    probeEnd();
    return 0;
}
