/*
 * Drawing calls made in a pseudo-random order, seed 1: lines, rectangles,
 * frames, text, bitmaps, copies and scrolls, each in its kinds, with clips,
 * patterns, fonts and underlines, in the display, a window on it and one
 * off it. After every 4 of them the draw window's clip and pattern, what a
 * scroll said it vacated, and the screen by hash (picture.h), the window off
 * it copied there first.
 */

#include "probe.h"
#include "picture.h"

static WinHandle windows[3];
static RectangleType boxed, vacated;

static RectangleType *box(Coord x, Coord y, Coord w, Coord h)
{
    boxed.topLeft.x = x;
    boxed.topLeft.y = y;
    boxed.extent.x = w;
    boxed.extent.y = h;
    return &boxed;
}

static void WinDrawWindowFrameOf(UInt16 which)
{
    WinHandle was = WinSetDrawWindow(windows[which]);

    WinDrawWindowFrame();
    WinSetDrawWindow(was);
}

static __attribute__((unused)) void bitmap(UInt16 id, Coord x, Coord y)
{
    MemHandle h = DmGetResource('Tbmp', id);

    WinDrawBitmap(MemHandleLock(h), x, y);
    MemHandleUnlock(h);
    DmReleaseResource(h);
}

static __attribute__((unused)) void scroll(Coord x, Coord y, Coord w, Coord h, WinDirectionType way, Coord by)
{
    WinScrollRectangle(box(x, y, w, h), way, by, &vacated);
}

static __attribute__((unused)) void pattern(UInt32 one, UInt32 two)
{
    UInt32 bits[2];

    bits[0] = one;
    bits[1] = two;
    WinSetPattern((const CustomPatternType *)bits);
}

static Char *put(Char *p, const RectangleType *r)
{
    const Coord *each = (const Coord *)r;
    UInt16 i;

    for (i = 0; i < 4; i++) {
        p = probeNumber(p, each[i]);
        *p++ = ' ';
        *p = 0;
    }
    return p;
}

static void told(UInt16 n)
{
    RectangleType r;
    UInt32 bits[2];
    Char *p;
    Char name[12];

    WinGetClip(&r);
    p = put(put(probeResult, &r), &vacated);
    WinGetPattern((CustomPatternType *)bits);
    StrIToH(p, bits[0]);
    StrIToH(p + 8, bits[1]);
    StrIToA(name, n);
    probe("state", name, probeResult);
    picture(name);
}

/* The window off the display, on it, which is as it was after. */
static void behind(UInt16 n, Coord w, Coord h)
{
    WinHandle was = WinGetDrawWindow();
    WinHandle saved;
    UInt16 error;
    Char name[16];

    WinSetDrawWindow(windows[0]);
    /* What the clip leaves out is not saved, and comes back as whatever the
     * memory had. */
    WinResetClip();
    saved = WinSaveBits(box(0, 0, 160, 160), &error);
    WinEraseWindow();
    WinCopyRectangle(windows[2], windows[0], box(0, 0, w, h), 0, 0, 0);
    StrPrintF(name, "behind %d", n);
    picture(name);
    WinRestoreBits(saved, 0, 0);
    WinSetDrawWindow(was);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 error;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    windows[0] = WinGetDisplayWindow();
    windows[1] = WinCreateWindow(box(65, 99, 57, 38), noFrame, false, false, &error);
    windows[2] = WinCreateOffscreenWindow(72, 45, screenFormat, &error);
    WinSetDrawWindow(windows[2]);
    WinEraseWindow();

    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    WinCopyRectangle(windows[2], windows[0], box(0, 28, 35, 8), 154, 85, 4);
    WinEraseRectangleFrame(dialogFrame, box(69, -5, 10, 8));
    WinSetDrawWindow(windows[0]);
    scroll(74, 5, 54, 143, winUp, 5);
    WinDrawGrayRectangleFrame(boldRoundFrame, box(63, 18, 129, 109));
    told(0);
    WinCopyRectangle(windows[2], windows[0], box(22, 23, 36, 22), 115, 117, 5);
    bitmap(10007, 100, 157);
    WinEraseRectangle(box(108, -1, 158, 152), 0);
    bitmap(10007, -9, 39);
    told(1);
    pattern(0xCF23CAE8, 0x21167D8F);
    WinSetUnderlineMode((UnderlineModeType)2);
    WinDrawChars("12:30 pm", 4, 79, 94);
    WinDrawChars("gypsy quay", 2, 128, 137);
    told(2);
    WinInvertRectangle(box(103, -9, 72, 64), 9);
    WinInvertChars("12:30 pm", 8, 30, 28);
    pattern(0xFA0B8518, 0x3586FCA7);
    scroll(129, 109, 18, 15, winRight, 7);
    told(3);
    behind(3, 72, 45);
    WinEraseRectangle(box(-5, 89, 83, 110), 4);
    WinCopyRectangle(windows[2], windows[0], box(32, 8, 1, 36), 66, 6, 6);
    WinSetDrawWindow(windows[0]);
    WinCopyRectangle(windows[0], windows[0], box(88, 25, 27, 111), 133, 105, 4);
    WinSetDrawWindow(windows[0]);
    WinDrawChars("gypsy quay", 4, 158, 87);
    told(4);
    WinCopyRectangle(windows[2], windows[0], box(44, 34, 16, 9), 132, 22, 1);
    WinSetDrawWindow(windows[0]);
    pattern(0xD7547080, 0x415AC400);
    WinInvertRectangle(box(75, 17, 155, 126), 8);
    WinSetDrawWindow(windows[0]);
    WinCopyRectangle(windows[0], windows[0], box(146, 140, 4, 19), 85, 25, 0);
    told(5);
    WinDrawRectangle(box(81, 63, 30, 118), 0);
    WinDrawRectangleFrame(noFrame, box(-9, 145, 24, 106));
    WinCopyRectangle(windows[1], windows[0], box(34, 29, 10, 9), 95, 29, 2);
    WinEraseChars("12:30 pm", 6, 68, 13);
    told(6);
    WinSetUnderlineMode((UnderlineModeType)2);
    WinDrawLine(126, 41, 102, 11);
    WinInvertChars("W", 1, 66, -2);
    WinCopyRectangle(windows[0], windows[0], box(68, 141, 10, 3), 136, 140, 0);
    told(7);
    behind(7, 72, 45);
    WinDrawChars("gypsy quay", 3, 62, 79);
    WinFillRectangle(box(24, 69, 132, 155), 3);
    FntSetFont((FontID)1);
    WinSetUnderlineMode((UnderlineModeType)0);
    told(8);
    WinFillRectangle(box(31, 54, 107, 147), 5);
    WinSetDrawWindow(windows[1]);
    WinFillRectangle(box(23, 13, 12, 6), 0);
    WinSetClip(box(44, 47, 47, 15));
    WinDrawRectangleFrame(simpleFrame, box(31, 23, 47, 18));
    told(9);
    WinSetUnderlineMode((UnderlineModeType)0);
    WinDrawChars("12:30 pm", 1, 3, 45);
    FntSetFont((FontID)0);
    WinEraseLine(68, -6, 44, 42);
    told(10);
    WinDrawRectangleFrame(roundFrame, box(43, 13, 5, 7));
    WinSetUnderlineMode((UnderlineModeType)0);
    WinFillRectangle(box(-9, 28, 16, 17), 4);
    WinSetDrawWindow(windows[1]);
    WinFillRectangle(box(62, 36, 44, 29), 0);
    told(11);
    behind(11, 72, 45);
    WinDrawGrayRectangleFrame(noFrame, box(41, 42, 3, 9));
    WinSetDrawWindow(windows[0]);
    WinDrawRectangle(box(18, 133, 140, 76), 0);
    scroll(115, 89, 20, 70, winRight, 10);
    WinDrawChars("fjord", 4, 162, 134);
    told(12);
    pattern(0x32864238, 0x5C03151C);
    WinFillLine(161, 87, 114, 51);
    WinSetDrawWindow(windows[2]);
    WinFillLine(68, 7, 65, 7);
    WinInvertLine(75, 26, 75, 53);
    told(13);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    WinDrawRectangle(box(33, -4, 3, 11), 0);
    WinDrawChars("gypsy quay", 9, 76, 23);
    bitmap(10005, 47, 53);
    WinDrawChars("fjord", 1, 39, 10);
    told(14);
    WinDrawRectangleFrame(dialogFrame, box(67, 39, 56, 16));
    scroll(20, 8, 50, 9, winRight, 11);
    WinDrawLine(39, 18, 1, 17);
    WinSetClip(box(-7, -5, 3, 14));
    told(15);
    behind(15, 72, 45);
    WinDrawRectangle(box(66, 44, 36, 8), 0);
    WinSetDrawWindow(windows[0]);
    scroll(140, 148, 13, 4, winRight, 22);
    WinResetClip();
    WinDrawRectangle(box(136, 61, 103, 41), 0);
    told(16);
    WinSetDrawWindow(windows[0]);
    WinDrawChars("gypsy quay", 9, 158, 126);
    WinSetDrawWindow(windows[0]);
    WinInvertRectangle(box(-2, 58, 111, 24), 7);
    WinDrawRectangleFrame(simpleFrame, box(37, 157, 85, 69));
    WinInvertLine(139, 32, 78, 32);
    told(17);
    WinDrawRectangle(box(157, 5, 157, 19), 1);
    WinInvertRectangle(box(97, -1, 1, 8), 0);
    WinSetDrawWindow(windows[2]);
    WinInvertChars("gypsy quay", 6, -8, 44);
    WinSetDrawWindow(windows[0]);
    WinInvertRectangle(box(86, 2, 81, 34), 6);
    told(18);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinDrawChars("W", 1, 102, 122);
    WinSetUnderlineMode((UnderlineModeType)1);
    WinInvertRectangle(box(57, 71, 134, 129), 1);
    told(19);
    behind(19, 72, 45);
    WinCopyRectangle(windows[0], windows[0], box(148, 14, 3, 13), 71, 71, 4);
    bitmap(10007, 52, 50);
    WinDrawRectangle(box(141, 75, 43, 8), 1);
    WinSetDrawWindow(windows[1]);
    WinDrawGrayRectangleFrame(simpleFrame, box(67, -9, 35, 18));
    told(20);
    WinFillRectangle(box(55, 29, 1, 3), 0);
    WinDrawChars("W", 1, -10, 25);
    WinEraseRectangleFrame(dialogFrame, box(18, 15, 24, 35));
    WinSetDrawWindow(windows[1]);
    WinResetClip();
    told(21);
    WinFillLine(53, 38, 53, 49);
    WinSetUnderlineMode((UnderlineModeType)2);
    pattern(0x71B5FF55, 0x9615A32E);
    WinSetDrawWindow(windows[0]);
    WinFillLine(52, 150, 82, 95);
    told(22);
    WinSetDrawWindow(windows[0]);
    bitmap(10007, 11, -11);
    WinDrawGrayLine(87, 104, 32, 104);
    WinCopyRectangle(windows[1], windows[0], box(31, 6, 23, 32), 93, 54, 3);
    WinInvertRectangle(box(11, 4, 2, 3), 0);
    told(23);
    behind(23, 72, 45);
    WinSetDrawWindow(windows[0]);
    WinSetUnderlineMode((UnderlineModeType)2);
    WinEraseChars("W", 1, 154, 14);
    WinEraseChars("fjord", 4, 161, 152);
    WinSetDrawWindow(windows[1]);
    WinCopyRectangle(windows[2], windows[1], box(36, 31, 35, 4), 1, -3, 6);
    told(24);
    WinEraseChars("gypsy quay", 5, 31, 43);
    WinEraseChars("W", 1, 0, 2);
    WinEraseChars("Rather a long text it is, too long", 14, 65, 20);
    scroll(34, 4, 2, 33, winLeft, 16);
    told(25);
    WinDrawChars("W", 1, 15, 8);
    WinInvertChars("12:30 pm", 1, 2, 2);
    WinEraseChars("fjord", 1, 27, 40);
    WinSetDrawWindow(windows[1]);
    WinDrawLine(5, -5, 5, -8);
    told(26);
    bitmap(10005, 19, 5);
    WinSetDrawWindow(windows[1]);
    WinDrawChars("12:30 pm", 8, 23, -12);
    WinDrawLine(56, 47, 56, 20);
    WinSetDrawWindow(windows[1]);
    WinDrawChars("12:30 pm", 7, 23, 22);
    told(27);
    behind(27, 72, 45);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    pattern(0xAF413D9D, 0x94B0CD98);
    WinSetDrawWindow(windows[1]);
    WinSetClip(box(45, 31, 1, 9));
    WinCopyRectangle(windows[1], windows[1], box(25, 3, 10, 18), 30, 11, 2);
    scroll(1, 24, 28, 10, winRight, 8);
    told(28);
    WinDrawLine(40, 13, 40, 41);
    WinInvertRectangleFrame(rectangleFrame, box(33, 23, 37, 23));
    WinSetDrawWindow(windows[1]);
    WinEraseChars("gypsy quay", 7, 8, -5);
    pattern(0x24F5A901, 0x0E580FFE);
    told(29);
    WinFillRectangle(box(2, 45, 35, 32), 0);
    WinSetDrawWindow(windows[0]);
    WinEraseRectangle(box(86, 149, 45, 102), 0);
    bitmap(10007, 72, 156);
    WinDrawChars("W", 1, 157, 37);
    told(30);
    pattern(0xCC4145BF, 0xD0A01524);
    WinInvertRectangleFrame(dialogFrame, box(27, 27, 28, 66));
    WinDrawChars("W", 1, -11, 127);
    WinSetDrawWindow(windows[2]);
    WinInvertRectangleFrame(dialogFrame, box(-10, 53, 3, 0));
    told(31);
    behind(31, 72, 45);
    WinEraseLine(56, -3, 37, -1);
    WinSetDrawWindow(windows[2]);
    WinFillRectangle(box(18, -11, 4, 7), 1);
    WinSetDrawWindow(windows[2]);
    WinSetUnderlineMode((UnderlineModeType)2);
    WinFillRectangle(box(13, 51, 47, 10), 2);
    told(32);
    WinSetDrawWindow(windows[1]);
    scroll(0, 4, 9, 17, winDown, 6);
    WinSetDrawWindow(windows[2]);
    WinCopyRectangle(windows[2], windows[2], box(25, 5, 41, 5), 56, 13, 1);
    WinFillRectangle(box(-5, -9, 49, 27), 0);
    WinCopyRectangle(windows[1], windows[2], box(47, 26, 3, 4), 18, 36, 2);
    told(33);
    WinEraseRectangleFrame(simpleFrame, box(32, 50, 12, 33));
    WinFillLine(67, 1, 28, 8);
    WinCopyRectangle(windows[0], windows[2], box(54, 98, 85, 60), 2, 43, 4);
    WinSetDrawWindow(windows[2]);
    WinCopyRectangle(windows[2], windows[2], box(61, 34, 10, 4), 62, 20, 2);
    told(34);
    WinSetDrawWindow(windows[0]);
    WinEraseChars("12:30 pm", 5, 159, 159);
    WinResetClip();
    WinDrawLine(125, 74, 125, 101);
    WinDrawLine(36, 118, 75, 1);
    told(35);
    behind(35, 72, 45);
    WinCopyRectangle(windows[0], windows[0], box(102, 131, 54, 19), 61, 108, 5);
    WinResetClip();
    bitmap(10007, 69, 26);
    WinInvertLine(121, -6, 13, -6);
    told(36);
    WinSetDrawWindow(windows[1]);
    scroll(21, 16, 35, 1, winDown, 29);
    bitmap(10006, 15, -3);
    WinCopyRectangle(windows[2], windows[1], box(36, 36, 6, 2), 65, 11, 5);
    WinSetDrawWindow(windows[1]);
    WinDrawRectangleFrame(simpleFrame, box(40, -7, 8, 11));
    told(37);
    WinInvertLine(49, -9, 58, -9);
    WinSetDrawWindow(windows[1]);
    WinSetUnderlineMode((UnderlineModeType)2);
    WinSetDrawWindow(windows[0]);
    scroll(50, 14, 47, 117, winLeft, 29);
    WinDrawLine(78, 44, 30, 44);
    told(38);
    WinEraseChars("W", 1, 9, 122);
    WinEraseChars("fjord", 5, 155, 6);
    WinCopyRectangle(windows[2], windows[0], box(43, 21, 3, 21), -7, 112, 3);
    WinSetDrawWindow(windows[2]);
    pattern(0x4D308418, 0x903E07B5);
    told(39);
    behind(39, 72, 45);
    scroll(58, 22, 4, 17, winRight, 6);
    bitmap(10004, 30, 6);
    WinDrawRectangleFrame(boldRoundFrame, box(57, -6, 2, 21));
    WinSetDrawWindow(windows[2]);
    WinDrawRectangleFrame(dialogFrame, box(-4, 4, 38, 27));
    told(40);
    pattern(0xF9196AA6, 0x7621211B);
    WinDrawRectangleFrame(dialogFrame, box(-3, 13, 30, 39));
    WinEraseChars("12:30 pm", 3, 14, 7);
    WinFillRectangle(box(-9, 35, 44, 33), 9);
    told(41);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    WinFillRectangle(box(58, 23, 40, 6), 0);
    WinSetDrawWindow(windows[2]);
    pattern(0x82E66B1D, 0x29BE8D82);
    WinSetDrawWindow(windows[0]);
    WinInvertLine(5, 43, 5, 2);
    FntSetFont((FontID)2);
    told(42);
    WinSetDrawWindow(windows[0]);
    WinDrawLine(49, 130, 132, 130);
    WinSetDrawWindow(windows[0]);
    WinEraseRectangle(box(65, 13, 5, 11), 1);
    WinSetDrawWindow(windows[1]);
    WinDrawRectangle(box(32, -9, 29, 13), 0);
    WinSetDrawWindow(windows[0]);
    pattern(0x6C3F81E6, 0xDF03202A);
    told(43);
    behind(43, 72, 45);
    WinSetDrawWindow(windows[0]);
    WinCopyRectangle(windows[2], windows[0], box(49, 5, 14, 16), 52, 37, 6);
    WinInvertChars("fjord", 3, 75, 33);
    pattern(0x0461587B, 0x5ECB3CA3);
    WinSetDrawWindow(windows[0]);
    WinFillRectangle(box(65, 133, 8, 11), 0);
    told(44);
    WinInvertChars("W", 1, 26, 22);
    WinDrawChars("gypsy quay", 8, 97, 27);
    bitmap(10006, -1, 37);
    WinDrawRectangleFrame(rectangleFrame, box(18, 35, 9, 70));
    told(45);
    WinDrawGrayRectangleFrame(dialogFrame, box(65, 71, 63, 93));
    WinDrawChars("W", 1, 38, 12);
    WinSetDrawWindow(windows[2]);
    WinSetUnderlineMode((UnderlineModeType)1);
    WinSetDrawWindow(windows[1]);
    WinEraseRectangle(box(13, 15, 18, 14), 2);
    told(46);
    WinSetDrawWindow(windows[1]);
    WinDrawRectangleFrame(roundFrame, box(34, -1, 5, 1));
    WinSetUnderlineMode((UnderlineModeType)0);
    WinInvertChars("fjord", 5, 32, -4);
    WinSetDrawWindow(windows[1]);
    WinDrawChars("gypsy quay", 6, 41, 42);
    told(47);
    behind(47, 72, 45);
    WinSetDrawWindow(windows[1]);
    WinInvertChars("W", 1, 20, 43);
    WinSetDrawWindow(windows[1]);
    WinInvertChars("W", 1, 66, 1);
    WinFillRectangle(box(38, 10, 37, 13), 3);
    WinDrawGrayLine(19, -10, 54, 20);
    told(48);
    WinFillRectangle(box(9, 24, 26, 1), 0);
    WinSetUnderlineMode((UnderlineModeType)0);
    WinEraseChars("W", 1, 33, 0);
    WinSetDrawWindow(windows[0]);
    scroll(31, 80, 68, 18, winDown, 10);
    told(49);
    WinSetDrawWindow(windows[2]);
    WinSetUnderlineMode((UnderlineModeType)0);
    pattern(0xBC0EB77F, 0x2DCD1C3F);
    WinEraseLine(44, 45, 44, 1);
    WinSetDrawWindow(windows[1]);
    scroll(31, 12, 10, 12, winDown, 26);
    told(50);
    WinDrawGrayLine(11, 44, 58, 44);
    scroll(21, 16, 7, 6, winRight, 17);
    WinFillRectangle(box(66, 35, 33, 10), 2);
    WinSetDrawWindow(windows[0]);
    WinInvertRectangle(box(104, 154, 27, 27), 7);
    told(51);
    behind(51, 72, 45);
    WinCopyRectangle(windows[1], windows[0], box(48, 9, 3, 4), 59, 89, 3);
    WinSetDrawWindow(windows[0]);
    WinSetUnderlineMode((UnderlineModeType)2);
    WinEraseRectangle(box(106, 70, 101, 138), 0);
    WinDrawChars("12:30 pm", 6, 140, 50);
    told(52);
    WinInvertChars("W", 1, 141, 140);
    bitmap(10005, 86, 159);
    WinSetDrawWindow(windows[2]);
    WinFillLine(28, 37, 28, 7);
    pattern(0xF92AA6B2, 0x46F5DE70);
    told(53);
    WinDrawRectangle(box(14, 12, 8, 2), 0);
    WinDrawChars("fjord", 1, 54, 4);
    WinFillRectangle(box(10, 16, 7, 9), 0);
    bitmap(10004, 6, 14);
    told(54);
    WinInvertChars("gypsy quay", 9, -9, 55);
    WinSetDrawWindow(windows[0]);
    WinSetClip(box(16, 90, 115, 148));
    WinSetDrawWindow(windows[1]);
    WinDrawRectangleFrame(simpleFrame, box(32, 47, 27, 28));
    WinSetDrawWindow(windows[0]);
    WinEraseLine(-7, 49, -7, 122);
    told(55);
    behind(55, 72, 45);

    probeEnd();
    return 0;
}
