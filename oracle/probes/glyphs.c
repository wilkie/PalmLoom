/*
 * Text drawn: every character of every font, strings at the screen's edges,
 * erased, inverted and underlined, and in a window with a clip.
 *
 * The glyphs are the ROM's, and their pictures are not to be committed
 * (`oracle/README.md`, "Text"), so a picture is recorded as what can be
 * compared and not looked at: `drawn` with the CRC-32 of the display's
 * bits, how many pixels are black, and the box they are in. Built with
 * PROBE_PICTURES, the probe records the rows too, as `draw` does: for
 * finding what differs, on one's own machine, and never to be committed.
 *
 * * `font`: each font's characters, sixteen to a picture, at (2, 2).
 * * `strings`: text at the screen's corners and past them, and the
 *   characters below a font's first, a tab and a newline.
 * * `modes`: WinEraseChars, WinInvertChars, WinDrawInvertedChars on white,
 *   black and gray.
 * * `underline`: each mode of WinSetUnderlineMode.
 * * `window`: in a window at (20, 30), clipped.
 */

#define ALLOW_ACCESS_TO_INTERNALS_OF_WINDOWS
#include "probe.h"

static UInt8 *screen;
static Int16 rowBytes, rows;

static UInt32 crc32(const UInt8 *bytes, UInt16 length)
{
    UInt32 crc = 0xFFFFFFFFUL;
    UInt16 i;
    Int16 bit;

    for (i = 0; i < length; i++) {
        crc ^= bytes[i];
        for (bit = 0; bit < 8; bit++)
            crc = (crc >> 1) ^ (0xEDB88320UL & (0 - (crc & 1)));
    }
    return ~crc;
}

/* The picture on the display now, as can be compared and not seen. */
static void picture(const Char *name)
{
    Int16 x, y, count = 0, left = 999, top = 999, right = -1, bottom = -1;
    UInt32 crc;
    UInt8 hash[4];
    Char *p;

    for (y = 0; y < rows; y++)
        for (x = 0; x < rowBytes * 8; x++)
            if ((screen[y * rowBytes + x / 8] >> (7 - x % 8)) & 1) {
                count++;
                if (x < left)
                    left = x;
                if (x > right)
                    right = x;
                if (y < top)
                    top = y;
                bottom = y;
            }
    crc = crc32(screen, (UInt16)(rowBytes * rows));
    hash[0] = (UInt8)(crc >> 24);
    hash[1] = (UInt8)(crc >> 16);
    hash[2] = (UInt8)(crc >> 8);
    hash[3] = (UInt8)crc;
    p = probeHex(probeResult, hash, 4);
    *p++ = ' ';
    p = probeNumber(p, count);
    if (count) {
        *p++ = ' ';
        p = probeNumber(p, left);
        *p++ = ' ';
        p = probeNumber(p, top);
        *p++ = ' ';
        p = probeNumber(p, right);
        *p++ = ' ';
        probeNumber(p, bottom);
    }
    probe("drawn", name, probeResult);
#ifdef PROBE_PICTURES
    for (y = 0; y < rows; y++) {
        Char args[48];
        Boolean any = false;

        for (x = 0; x < rowBytes; x++)
            any |= screen[y * rowBytes + x] != 0;
        if (!any)
            continue;
        StrCopy(args, name);
        p = args + StrLen(args);
        *p++ = ' ';
        probeNumber(p, y);
        probeHex(probeResult, screen + y * rowBytes, (UInt16)rowBytes);
        probe("screen", args, probeResult);
    }
#endif
}

static void box(RectangleType *r, Coord x, Coord y, Coord w, Coord h)
{
    r->topLeft.x = x;
    r->topLeft.y = y;
    r->extent.x = w;
    r->extent.y = h;
}

static void named(Char *out, const Char *what, Int16 n)
{
    StrCopy(out, what);
    out += StrLen(out);
    *out++ = ' ';
    probeNumber(out, n);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    WindowType *w;
    WinHandle win;
    RectangleType r;
    Char args[48], text[16];
    Int16 font, c, i, mode;
    UInt16 err;
    static const CustomPatternType gray = {0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55};

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    w = (WindowType *)WinGetDisplayWindow();
    screen = (UInt8 *)w->displayAddrV20;
    rows = w->displayHeightV20;
    rowBytes = (Int16)((w->displayWidthV20 + 7) / 8);

    probeNote("font");
    for (font = 0; font <= largeBoldFont; font++) {
        const FontType *f;

        FntSetFont((FontID)font);
        f = FntGetFontPtr();
        for (c = 0; c < 256; c += 16) {
            if (c + 15 < f->firstChar || c > f->lastChar + 1)
                continue;
            for (i = 0; i < 16; i++)
                text[i] = (Char)(c + i);
            WinEraseWindow();
            WinDrawChars(text, 16, 2, 2);
            named(args, "font", font);
            StrCat(args, " from ");
            probeNumber(args + StrLen(args), c);
            picture(args);
        }
    }

    probeNote("strings");
    FntSetFont(stdFont);
    {
        static const struct {
            const Char *name;
            const Char *text;
            Coord x, y;
        } strings[] = {
            {"at 0 0", "Hello, world!", 0, 0},
            {"at the right", "Hello, world!", 140, 50},
            {"past the left", "Hello, world!", -7, 60},
            {"past the top", "Hello, world!", 10, -5},
            {"past the bottom", "Hello, world!", 10, 153},
            {"far past", "Hello", 200, 200},
            {"tab and newline", "a\tb\nc", 10, 80},
            {"below the first", "\001\002\003\010x", 10, 100},
            {"high", "\200\225\251\377\341", 10, 120},
        };

        for (i = 0; i < (Int16)(sizeof strings / sizeof strings[0]); i++) {
            WinEraseWindow();
            WinDrawChars(strings[i].text, (Int16)StrLen(strings[i].text), strings[i].x, strings[i].y);
            picture(strings[i].name);
        }
        WinEraseWindow();
        WinDrawChars("Hello", 0, 10, 10);
        WinDrawChars("Hello", 3, 10, 30);
        picture("lengths 0 and 3");
    }

    probeNote("modes");
    for (font = 0; font <= 2; font += 2) {
        FntSetFont((FontID)font);
        for (mode = 0; mode < 3; mode++) {
            static const Char *const grounds[] = {"white", "black", "gray"};

            WinEraseWindow();
            box(&r, 0, 0, 160, 60);
            if (mode == 1)
                WinDrawRectangle(&r, 0);
            if (mode == 2) {
                WinSetPattern((const CustomPatternType *)&gray);
                WinFillRectangle(&r, 0);
            }
            WinDrawChars("Draw", 4, 5, 5);
            WinEraseChars("Erase", 5, 5, 20);
            WinInvertChars("Invert", 6, 5, 35);
            WinDrawInvertedChars("Inverted", 8, 70, 5);
            WinDrawChars("Wj", 2, 70, 20);
            WinInvertChars("Wj", 2, 72, 22);
            named(args, grounds[mode], font);
            picture(args);
        }
    }

    probeNote("underline");
    for (font = 0; font <= 2; font += 2) {
        FntSetFont((FontID)font);
        for (mode = 0; mode < 3; mode++) {
            WinEraseWindow();
            named(args, "the mode before", mode);
            probeNumber(probeResult, WinSetUnderlineMode((UnderlineModeType)mode));
            probe("underline", args, probeResult);
            WinDrawChars("Under lined gj", 14, 5, 5);
            WinDrawChars("x", 1, 3, 30);
            WinEraseChars("Erased", 6, 5, 50);
            WinDrawInvertedChars("Inv", 3, 5, 70);
            named(args, "mode", mode);
            StrCat(args, " font ");
            probeNumber(args + StrLen(args), font);
            picture(args);
        }
    }
    probeNumber(probeResult, WinSetUnderlineMode(noUnderline));
    probe("underline", "the mode at the end", probeResult);

    probeNote("window");
    FntSetFont(stdFont);
    WinEraseWindow();
    box(&r, 20, 30, 60, 40);
    win = WinCreateWindow(&r, simpleFrame, false, false, &err);
    WinSetDrawWindow(win);
    WinDrawWindowFrame();
    box(&r, 5, 5, 30, 20);
    WinSetClip(&r);
    WinDrawChars("Clipped text here", 17, 0, 0);
    WinDrawChars("Second line", 11, 10, 15);
    WinResetClip();
    WinDrawChars("Past the right side", 19, 20, 28);
    picture("in a window");
    WinDeleteWindow(win, false);
    WinSetDrawWindow(WinGetDisplayWindow());

    WinEraseWindow();
    probeEnd();
    return 0;
}
