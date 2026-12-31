/*
 * Drawing calls made in a pseudo-random order, seed 2: lines, rectangles,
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
    windows[1] = WinCreateWindow(box(108, 23, 47, 41), dialogFrame, false, false, &error);
    windows[2] = WinCreateOffscreenWindow(50, 76, screenFormat, &error);
    WinSetDrawWindow(windows[2]);
    WinEraseWindow();

    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    WinFillRectangle(box(159, 66, 55, 156), 10);
    WinEraseLine(118, 83, 81, 107);
    WinEraseRectangle(box(122, 30, 61, 60), 5);
    pattern(0xE8168561, 0xE89204E2);
    told(0);
    WinCopyRectangle(windows[2], windows[0], box(29, 67, 8, 8), 139, 78, 2);
    scroll(89, 145, 59, 8, winDown, 10);
    FntSetFont((FontID)7);
    WinDrawRectangleFrame(simpleFrame, box(81, 163, 20, 88));
    told(1);
    WinDrawRectangleFrame(simpleFrame, box(0, 57, 28, 134));
    WinFillLine(171, -4, 171, 5);
    WinCopyRectangle(windows[2], windows[0], box(2, 31, 10, 3), 83, 53, 0);
    WinDrawChars("12:30 pm", 5, 145, 148);
    told(2);
    WinDrawChars("gypsy quay", 8, 147, 168);
    WinInvertRectangle(box(20, 120, 101, 125), 0);
    WinDrawChars("gypsy quay", 3, 143, 95);
    WinSetDrawWindow(windows[1]);
    WinInvertRectangleFrame(noFrame, box(17, -8, 15, 29));
    told(3);
    behind(3, 50, 76);
    WinDrawRectangle(box(34, 20, 18, 34), 0);
    WinEraseRectangle(box(8, 2, 6, 16), 0);
    WinSetDrawWindow(windows[0]);
    WinDrawRectangleFrame(dialogFrame, box(121, 159, 80, 138));
    pattern(0x94D2C3A6, 0x2E64C3E0);
    told(4);
    WinInvertChars("Rather a long text it is, too long", 2, 157, 110);
    scroll(15, 105, 125, 30, winDown, 28);
    WinInvertLine(6, -11, 6, 113);
    WinDrawChars("gypsy quay", 2, 171, 106);
    told(5);
    WinSetClip(box(73, 152, 55, 27));
    WinEraseChars("12:30 pm", 7, 115, 62);
    FntSetFont((FontID)7);
    WinDrawLine(135, 12, 10, 162);
    told(6);
    WinEraseRectangle(box(87, 47, 85, 113), 4);
    scroll(60, 103, 46, 51, winDown, 14);
    WinResetClip();
    WinFillLine(93, 168, 45, 124);
    told(7);
    behind(7, 50, 76);
    WinDrawRectangle(box(150, -10, 135, 120), 0);
    WinDrawGrayRectangleFrame(dialogFrame, box(43, 133, 56, 26));
    WinCopyRectangle(windows[1], windows[0], box(16, 32, 19, 3), 136, 37, 3);
    WinEraseLine(6, 77, 139, 112);
    told(8);
    WinFillRectangle(box(116, 105, 1, 9), 0);
    WinDrawChars("W", 1, 148, 22);
    WinSetClip(box(-12, 81, 6, 9));
    WinInvertChars("Rather a long text it is, too long", 26, 125, 170);
    told(9);
    WinFillRectangle(box(11, 118, 101, 153), 0);
    WinDrawGrayLine(66, -2, 16, 16);
    WinSetDrawWindow(windows[1]);
    scroll(8, 28, 14, 5, winLeft, 5);
    WinSetDrawWindow(windows[0]);
    WinDrawGrayRectangleFrame(noFrame, box(108, 36, 96, 48));
    told(10);
    pattern(0x94B31462, 0xB0A2BEFB);
    WinDrawGrayLine(70, 90, 82, 90);
    WinInvertRectangle(box(10, 35, 98, 33), 0);
    WinSetDrawWindow(windows[0]);
    WinCopyRectangle(windows[2], windows[0], box(18, 60, 10, 12), 154, 99, 2);
    told(11);
    behind(11, 50, 76);
    WinSetDrawWindow(windows[1]);
    WinInvertChars("gypsy quay", 4, 0, 6);
    WinSetDrawWindow(windows[0]);
    WinDrawRectangle(box(144, -1, 96, 157), 2);
    WinCopyRectangle(windows[0], windows[0], box(13, 100, 122, 32), 57, 21, 4);
    WinSetClip(box(127, 147, 151, 131));
    told(12);
    scroll(151, 32, 2, 45, winUp, 12);
    WinCopyRectangle(windows[2], windows[0], box(5, 43, 42, 30), 169, -10, 0);
    WinInvertLine(109, 49, 39, 127);
    WinDrawRectangleFrame(roundFrame, box(123, 49, 7, 0));
    told(13);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    WinSetDrawWindow(windows[0]);
    pattern(0x81D07FBA, 0xC7EC30F0);
    WinFillRectangle(box(29, 118, 2, 10), 0);
    WinSetDrawWindow(windows[1]);
    WinFillRectangle(box(43, 6, 26, 21), 0);
    WinSetDrawWindow(windows[1]);
    FntSetFont((FontID)0);
    told(14);
    WinSetDrawWindow(windows[1]);
    WinDrawRectangleFrame(popupFrame, box(-7, 5, 17, 31));
    WinDrawGrayLine(13, 1, 47, 1);
    WinDrawChars("gypsy quay", 7, 23, -4);
    WinFillRectangle(box(56, 38, 13, 28), 0);
    told(15);
    behind(15, 50, 76);
    scroll(12, 30, 22, 5, winUp, 5);
    WinInvertChars("W", 1, 48, 16);
    WinSetDrawWindow(windows[0]);
    WinDrawChars("12:30 pm", 7, 38, 68);
    WinCopyRectangle(windows[2], windows[0], box(4, 57, 18, 3), 170, -8, 3);
    told(16);
    WinEraseChars("fjord", 5, 48, 26);
    WinCopyRectangle(windows[1], windows[0], box(7, 29, 26, 7), 152, 42, 3);
    WinFillLine(60, 43, 142, 43);
    WinDrawLine(47, 119, 168, 119);
    told(17);
    WinSetDrawWindow(windows[0]);
    WinInvertRectangle(box(21, 154, 5, 3), 0);
    WinInvertLine(14, 152, 67, 118);
    bitmap(10006, 75, 163);
    WinDrawLine(60, 118, 77, 160);
    told(18);
    WinEraseRectangle(box(7, 164, 157, 112), 3);
    WinInvertRectangleFrame(noFrame, box(-8, 139, 91, 47));
    WinFillLine(44, 91, 50, 91);
    pattern(0xEBC4E101, 0x67345A98);
    told(19);
    behind(19, 50, 76);
    WinFillRectangle(box(20, 27, 118, 96), 9);
    bitmap(10005, 99, 141);
    WinSetDrawWindow(windows[2]);
    WinSetClip(box(11, 7, 37, 33));
    WinInvertLine(22, 87, 42, 87);
    told(20);
    scroll(15, 20, 30, 19, winLeft, 13);
    WinSetDrawWindow(windows[2]);
    scroll(39, 66, 8, 2, winRight, 14);
    WinFillRectangle(box(34, 59, 10, 30), 0);
    WinInvertChars("Rather a long text it is, too long", 1, 10, 40);
    told(21);
    bitmap(10006, -7, 14);
    WinSetClip(box(39, 10, 21, 11));
    WinInvertLine(44, 0, -11, 30);
    WinInvertChars("W", 1, 49, 69);
    told(22);
    WinDrawGrayLine(38, 60, 52, 60);
    WinEraseRectangleFrame(noFrame, box(11, 18, 42, 29));
    bitmap(10005, 14, 53);
    WinDrawRectangleFrame(popupFrame, box(11, 50, 47, 18));
    told(23);
    behind(23, 50, 76);
    WinSetDrawWindow(windows[2]);
    WinEraseLine(13, 82, 34, 2);
    WinSetClip(box(-3, 47, 7, 10));
    WinSetUnderlineMode((UnderlineModeType)0);
    scroll(3, 19, 15, 55, winLeft, 20);
    told(24);
    WinInvertRectangle(box(1, 12, 3, 0), 0);
    WinDrawGrayRectangleFrame(popupFrame, box(52, 79, 23, 17));
    WinDrawGrayLine(-10, 31, 5, 82);
    WinDrawRectangle(box(25, 26, 10, 2), 0);
    told(25);
    FntSetFont((FontID)1);
    WinDrawGrayLine(17, 30, 30, 42);
    WinCopyRectangle(windows[0], windows[2], box(107, 57, 41, 35), 55, 3, 4);
    WinDrawLine(3, -1, 3, 28);
    told(26);
    WinSetDrawWindow(windows[1]);
    WinEraseLine(39, 46, 2, 46);
    WinSetDrawWindow(windows[0]);
    WinEraseChars("12:30 pm", 1, 30, 21);
    WinSetDrawWindow(windows[0]);
    WinDrawChars("W", 1, 164, 12);
    WinSetClip(box(53, 133, 8, 4));
    told(27);
    behind(27, 50, 76);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    scroll(134, 108, 19, 45, winLeft, 17);
    WinSetDrawWindow(windows[0]);
    pattern(0x8A837E32, 0x7863FF84);
    WinEraseRectangleFrame(rectangleFrame, box(59, 28, 95, 28));
    WinFillRectangle(box(36, 117, 42, 19), 7);
    told(28);
    WinSetDrawWindow(windows[1]);
    WinCopyRectangle(windows[2], windows[1], box(19, 29, 6, 47), 11, 16, 3);
    WinDrawRectangle(box(13, 17, 17, 36), 4);
    WinEraseChars("gypsy quay", 6, 39, -6);
    WinSetDrawWindow(windows[0]);
    WinInvertChars("gypsy quay", 1, 41, 82);
    told(29);
    WinDrawLine(45, 34, 156, 34);
    WinSetUnderlineMode((UnderlineModeType)1);
    WinSetDrawWindow(windows[0]);
    WinDrawChars("Rather a long text it is, too long", 2, 7, 40);
    WinFillRectangle(box(-7, 77, 28, 100), 0);
    told(30);
    WinSetDrawWindow(windows[0]);
    WinEraseRectangle(box(29, 146, 140, 9), 0);
    WinDrawGrayLine(0, 43, 31, 19);
    WinDrawRectangleFrame(boldRoundFrame, box(9, 153, 2, 9));
    bitmap(10006, 35, 41);
    told(31);
    behind(31, 50, 76);
    pattern(0xA852C13D, 0x23DCBB62);
    WinFillRectangle(box(78, 61, 109, 153), 10);
    WinSetDrawWindow(windows[2]);
    WinResetClip();
    WinInvertRectangle(box(49, 35, 9, 56), 0);
    told(32);
    WinDrawGrayLine(43, 5, 43, -12);
    WinSetDrawWindow(windows[1]);
    WinFillRectangle(box(52, 16, 1, 0), 0);
    WinDrawRectangleFrame(dialogFrame, box(42, -9, 2, 12));
    WinDrawRectangle(box(56, 22, 2, 9), 0);
    told(33);
    WinDrawChars("gypsy quay", 5, 1, 46);
    WinDrawChars("12:30 pm", 5, 2, 9);
    scroll(7, 31, 26, 6, winUp, 14);
    WinSetDrawWindow(windows[1]);
    WinEraseChars("gypsy quay", 5, 18, 40);
    told(34);
    WinFillLine(41, 18, 23, 4);
    WinSetDrawWindow(windows[2]);
    WinDrawChars("fjord", 2, 5, 78);
    WinDrawRectangle(box(32, 74, 6, 8), 0);
    WinEraseRectangleFrame(popupFrame, box(19, -12, 18, 8));
    told(35);
    behind(35, 50, 76);
    WinCopyRectangle(windows[0], windows[2], box(116, 118, 34, 11), 45, 85, 4);
    WinSetDrawWindow(windows[2]);
    WinInvertLine(6, 79, 22, 79);
    WinDrawChars("Rather a long text it is, too long", 14, 4, -4);
    WinDrawLine(-6, 12, 41, -4);
    told(36);
    WinSetDrawWindow(windows[1]);
    WinDrawChars("fjord", 5, 31, 51);
    WinDrawChars("12:30 pm", 5, 0, 40);
    WinSetDrawWindow(windows[0]);
    WinSetUnderlineMode((UnderlineModeType)1);
    WinSetDrawWindow(windows[1]);
    WinSetUnderlineMode((UnderlineModeType)1);
    told(37);
    WinInvertRectangle(box(47, 43, 6, 26), 1);
    WinResetClip();
    WinDrawLine(56, 34, 10, 34);
    WinEraseChars("fjord", 4, 27, 38);
    told(38);
    WinDrawChars("Rather a long text it is, too long", 22, 21, 11);
    WinCopyRectangle(windows[1], windows[1], box(8, 17, 13, 13), 4, -10, 0);
    WinSetUnderlineMode((UnderlineModeType)1);
    WinEraseRectangleFrame(noFrame, box(16, 42, 41, 32));
    told(39);
    behind(39, 50, 76);
    WinDrawLine(36, -9, -2, 0);
    pattern(0x73F9E846, 0x566C1EBA);
    scroll(32, 21, 5, 5, winRight, 14);
    WinSetDrawWindow(windows[1]);
    WinDrawChars("12:30 pm", 5, 55, 39);
    told(40);
    pattern(0xE6880856, 0xDA8D4E55);
    WinDrawChars("fjord", 5, 15, 43);
    WinSetDrawWindow(windows[2]);
    WinDrawRectangleFrame(simpleFrame, box(56, 76, 32, 1));
    WinDrawChars("W", 1, 31, 9);
    told(41);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    scroll(13, 43, 15, 6, winLeft, 1);
    WinSetDrawWindow(windows[1]);
    WinSetClip(box(0, 0, 6, 3));
    WinSetDrawWindow(windows[0]);
    bitmap(10006, 131, 8);
    WinInvertLine(102, 150, 102, 127);
    told(42);
    WinSetDrawWindow(windows[0]);
    WinDrawLine(50, 92, 99, 116);
    WinCopyRectangle(windows[2], windows[0], box(23, 4, 23, 53), 72, 120, 3);
    WinEraseRectangle(box(11, 10, 122, 12), 0);
    WinSetUnderlineMode((UnderlineModeType)2);
    told(43);
    behind(43, 50, 76);
    WinDrawRectangle(box(21, 123, 49, 55), 0);
    WinSetDrawWindow(windows[0]);
    WinInvertLine(90, 127, 91, 127);
    WinInvertRectangle(box(24, 14, 3, 3), 0);
    WinSetDrawWindow(windows[0]);
    pattern(0xB7131B83, 0x48F73BEF);
    told(44);
    WinSetDrawWindow(windows[2]);
    WinDrawChars("12:30 pm", 3, 18, 82);
    WinEraseRectangle(box(18, -2, 31, 3), 0);
    FntSetFont((FontID)1);
    WinEraseChars("fjord", 3, 28, 66);
    told(45);
    WinFillLine(0, -10, 14, -10);
    WinDrawLine(6, -1, 6, 63);
    WinDrawGrayLine(-1, 27, 18, 39);
    WinSetDrawWindow(windows[2]);
    pattern(0x7A0430BA, 0x8C761A4E);
    told(46);
    WinSetDrawWindow(windows[0]);
    bitmap(10005, 152, 80);
    WinFillRectangle(box(55, 25, 7, 107), 3);
    WinCopyRectangle(windows[1], windows[0], box(4, 4, 42, 31), 77, 92, 1);
    WinSetDrawWindow(windows[2]);
    WinCopyRectangle(windows[0], windows[2], box(112, 8, 9, 52), 3, 40, 0);
    told(47);
    behind(47, 50, 76);
    WinSetDrawWindow(windows[2]);
    WinInvertRectangleFrame(dialogFrame, box(50, -10, 11, 8));
    scroll(13, 36, 31, 5, winDown, 15);
    WinSetDrawWindow(windows[1]);
    WinCopyRectangle(windows[1], windows[1], box(32, 0, 6, 40), 22, -10, 5);
    WinEraseRectangleFrame(simpleFrame, box(16, 20, 5, 6));
    told(48);
    WinInvertChars("fjord", 5, 46, -10);
    WinSetUnderlineMode((UnderlineModeType)2);
    WinFillLine(-2, 5, -2, 47);
    WinFillRectangle(box(22, 26, 9, 8), 0);
    told(49);
    WinSetUnderlineMode((UnderlineModeType)2);
    WinResetClip();
    WinDrawRectangleFrame(roundFrame, box(13, 45, 40, 39));
    WinCopyRectangle(windows[1], windows[1], box(0, 24, 27, 10), 7, 38, 0);
    told(50);
    WinEraseLine(19, 21, 35, 25);
    WinSetClip(box(42, 16, 9, 0));
    WinDrawRectangle(box(10, 12, 31, 35), 0);
    WinFillLine(42, 29, 42, 12);
    told(51);
    behind(51, 50, 76);
    bitmap(10007, 40, 11);
    WinSetClip(box(37, 23, 11, 3));
    WinEraseChars("12:30 pm", 1, 5, 38);
    WinFillRectangle(box(41, 13, 33, 24), 0);
    told(52);
    WinEraseRectangle(box(12, 31, 39, 6), 0);
    WinEraseChars("gypsy quay", 10, 8, 47);
    WinCopyRectangle(windows[2], windows[1], box(16, 7, 22, 4), 21, 14, 2);
    WinEraseChars("W", 1, 27, 47);
    told(53);
    FntSetFont((FontID)7);
    WinDrawLine(24, -8, 24, -10);
    WinCopyRectangle(windows[2], windows[1], box(17, 30, 27, 4), -11, 33, 1);
    WinCopyRectangle(windows[1], windows[1], box(17, 11, 13, 24), 18, 26, 3);
    told(54);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinSetDrawWindow(windows[1]);
    WinDrawRectangleFrame(noFrame, box(-5, 32, 1, 35));
    WinSetClip(box(10, -9, 39, 34));
    WinInvertLine(8, -1, 31, 5);
    told(55);
    behind(55, 50, 76);

    probeEnd();
    return 0;
}
