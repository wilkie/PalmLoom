/*
 * Bits saved and put back under clips in one window or another, among
 * drawing calls made in a pseudo-random order, seed 1: lines, rectangles,
 * frames, text, bitmaps and copies, each in its kinds, with clips, in the
 * display, a dialog on it that is drawn, the bits behind it saved, and
 * erased among them, and a window off it. After every 8 of them the draw window's clip and pattern, what a
 * scroll said it vacated, and the screen by hash (picture.h), the window off
 * it copied there first.
 */

#include "probe.h"
#include "picture.h"
#include "alerts.h"

static WinHandle windows[3];
static FormPtr form;
static RectangleType boxed, vacated;

static RectangleType *box(Coord x, Coord y, Coord w, Coord h)
{
    boxed.topLeft.x = x;
    boxed.topLeft.y = y;
    boxed.extent.x = w;
    boxed.extent.y = h;
    return &boxed;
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

/* Bits of the draw window saved, all of its clip: they are put back in
 * a window at a point, under a clip of its own. */
static void saved(Coord x, Coord y, Coord w, Coord h, UInt16 to, Coord cx, Coord cy, Coord cw, Coord ch, Coord tx, Coord ty)
{
    static WinHandle bits;
    UInt16 error;

    WinResetClip();
    bits = WinSaveBits(box(x, y, w, h), &error);
    WinInvertRectangle(box(x, y, w, h), 0);
    WinSetDrawWindow(windows[to]);
    WinSetClip(box(cx, cy, cw, ch));
    /* Kept compressed, they cannot be cut on the left or above. */
    ALERTS("WinRestoreBits", "", (WinRestoreBits(bits, tx, ty), bits = 0, 0));
    if (bits)
        WinDeleteWindow(bits, false);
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
    alertsOpen();
    windows[0] = WinGetDisplayWindow();
    form = FrmInitForm(2000);
    FrmSetActiveForm(form);
    windows[1] = FrmGetWindowHandle(form);
    windows[2] = WinCreateOffscreenWindow(72, 45, screenFormat, &error);
    WinSetDrawWindow(windows[2]);
    WinEraseWindow();

    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    saved(7, 5, 7, 139, 0, 166, 102, 59, 152, 11, -2);
    saved(59, 56, 96, 59, 1, -5, 123, 7, 7, 40, 62);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[1]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[1]);
    saved(5, 14, 32, 17, 0, 41, 30, 8, 11, -5, 27);
    saved(43, 43, 64, 30, 0, 82, 113, 121, 12, 35, 57);
    WinInvertLine(128, 47, 86, 119);
    told(0);
    WinSetDrawWindow(windows[0]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    bitmap(10005, 147, 144);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    bitmap(10005, 51, 56);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    WinSetDrawWindow(windows[1]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[1]);
    WinSetDrawWindow(windows[0]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    WinSetDrawWindow(windows[2]);
    saved(54, 3, 10, 9, 0, 76, 54, 68, 42, 37, 2);
    told(1);
    WinSetDrawWindow(windows[0]);
    WinFillRectangle(box(67, 64, 107, 145), 0);
    saved(51, 88, 13, 27, 2, 133, 105, 11, 9, 58, 105);
    WinSetDrawWindow(windows[0]);
    saved(4, 40, 48, 110, 1, 158, 87, 128, 5, 20, 28);
    saved(43, 17, 8, 18, 0, 15, 5, 54, 25, 27, -1);
    WinSetDrawWindow(windows[0]);
    saved(94, 86, 32, 15, 1, 30, 125, 5, 9, 89, 104);
    WinEraseRectangleFrame(noFrame, box(50, -4, 50, 7));
    saved(4, 18, 32, 8, 2, 6, 41, 1, 9, -11, 15);
    saved(1, 0, 12, 27, 0, 25, 56, 59, 18, -17, -8);
    told(2);
    WinSetDrawWindow(windows[2]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[2]);
    saved(5, 1, 2, 19, 2, 57, 25, 62, 21, 23, 1);
    WinDrawChars("Rather a long text it is, too long", 31, 28, 39);
    saved(11, 28, 6, 11, 0, 21, 11, 40, 13, 15, 27);
    WinSetDrawWindow(windows[0]);
    WinDrawRectangleFrame(rectangleFrame, box(69, 136, 78, 63));
    WinSetDrawWindow(windows[0]);
    saved(91, 126, 48, 10, 0, 90, 6, 19, 20, 103, 126);
    WinSetDrawWindow(windows[2]);
    saved(16, 13, 10, 3, 1, 10, 10, 19, 21, 35, 28);
    WinCopyRectangle(windows[1], windows[1], box(4, 21, 29, 14), 14, -1, 4);
    told(3);
    behind(3, 72, 45);
    bitmap(10006, 44, 42);
    WinInvertChars("W", 1, 41, 24);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[1]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[1]);
    saved(10, 16, 14, 10, 1, 23, 29, 1, 8, 9, 31);
    saved(11, 4, 16, 28, 0, 47, 26, 1, 9, 27, -13);
    WinFillRectangle(box(88, 171, 99, 132), 0);
    WinDrawChars("fjord", 4, 53, 148);
    told(4);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    saved(71, 63, 48, 96, 2, 42, 18, 137, 105, 51, 55);
    WinResetClip();
    WinSetDrawWindow(windows[0]);
    bitmap(10006, 57, 67);
    WinFillLine(19, 41, 18, 133);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    saved(86, 146, 64, 3, 2, 123, 70, 7, 11, 90, 150);
    WinSetDrawWindow(windows[0]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    told(5);
    WinResetClip();
    WinSetDrawWindow(windows[1]);
    WinCopyRectangle(windows[2], windows[1], box(37, 1, 27, 41), 62, 15, 1);
    WinFillLine(38, 38, 38, 46);
    WinInvertRectangle(box(57, 7, 4, 7), 2);
    bitmap(10004, 63, 15);
    saved(4, 2, 32, 34, 2, 23, 26, 34, 14, 7, 11);
    saved(45, 14, 13, 18, 1, 82, -6, 10, 11, 36, 24);
    WinDrawLine(66, 9, 67, 13);
    told(6);
    WinInvertChars("fjord", 4, 12, -8);
    WinCopyRectangle(windows[0], windows[1], box(52, 78, 9, 14), 5, 37, 1);
    WinSetClip(box(51, 47, 2, 0));
    WinDrawChars("fjord", 1, 55, 40);
    WinSetDrawWindow(windows[0]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    WinDrawRectangleFrame(simpleFrame, box(103, 171, 128, 152));
    saved(40, 38, 96, 117, 0, 110, 69, 149, 74, 20, 42);
    WinSetDrawWindow(windows[2]);
    WinDrawLine(57, -5, 57, 56);
    told(7);
    behind(7, 72, 45);
    WinSetDrawWindow(windows[1]);
    saved(43, 26, 14, 4, 2, 3, 15, 0, 7, 51, 30);
    saved(54, 35, 16, 3, 1, 22, 21, 32, 16, 69, 41);
    WinDrawGrayRectangleFrame(rectangleFrame, box(56, 15, 5, 18));
    WinDrawRectangle(box(7, -9, 55, 28), 0);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[1]);
    WinDrawGrayRectangleFrame(simpleFrame, box(45, -11, 18, 6));
    WinDrawChars("Rather a long text it is, too long", 28, -5, 34);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[1]);
    told(8);
    saved(47, 5, 4, 24, 1, 45, 21, 47, 34, 60, 5);
    WinSetDrawWindow(windows[1]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[1]);
    WinInvertChars("Rather a long text it is, too long", 21, 29, 35);
    WinInvertRectangleFrame(noFrame, box(45, 5, 24, 25));
    WinSetDrawWindow(windows[0]);
    saved(92, 94, 48, 40, 1, 122, 113, 65, 63, 110, 95);
    WinEraseChars("W", 1, 9, -11);
    WinDrawRectangleFrame(dialogFrame, box(57, 31, 7, 14));
    FrmEraseForm(form);
    WinSetDrawWindow(windows[1]);
    told(9);
    WinSetClip(box(13, 26, 16, 28));
    FrmDrawForm(form);
    WinSetDrawWindow(windows[1]);
    WinFillLine(53, 38, 53, 49);
    saved(33, 13, 16, 17, 1, 57, -5, 33, 21, 51, 33);
    saved(40, 0, 14, 37, 0, 45, 7, 7, 9, 43, 6);
    saved(68, 118, 32, 24, 2, 156, 159, 1, 1, 78, 119);
    saved(47, 8, 16, 19, 1, 2, 49, 54, 10, 43, 20);
    saved(45, 13, 2, 3, 0, 41, 32, 22, 32, 38, 2);
    told(10);
    WinSetDrawWindow(windows[0]);
    bitmap(10004, 14, 52);
    WinSetDrawWindow(windows[2]);
    WinEraseChars("fjord", 1, -6, 15);
    WinEraseRectangleFrame(simpleFrame, box(75, 23, 11, 0));
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    saved(63, 34, 4, 10, 1, 77, 13, 4, 6, 74, 20);
    WinSetDrawWindow(windows[2]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[2]);
    saved(24, 26, 32, 3, 2, 0, 17, 35, 16, 42, 38);
    WinSetDrawWindow(windows[1]);
    saved(38, 15, 8, 11, 0, 22, 5, 20, 18, 56, 6);
    told(11);
    behind(11, 72, 45);
    WinInvertChars("W", 1, 136, 165);
    WinFillRectangle(box(18, 20, 66, 58), 8);
    WinSetDrawWindow(windows[0]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    saved(132, 97, 1, 8, 1, 66, 145, 11, 3, 134, 85);
    WinSetDrawWindow(windows[0]);
    WinInvertChars("Rather a long text it is, too long", 16, 162, 134);
    WinInvertChars("Rather a long text it is, too long", 1, 0, 80);
    saved(103, 23, 32, 136, 1, 70, 16, 33, 156, 119, 29);
    WinFillRectangle(box(38, 7, 41, 20), 0);
    told(12);
    saved(34, 8, 16, 9, 1, 10, 3, 6, 4, 22, 13);
    WinDrawLine(35, -8, 67, -8);
    saved(23, 28, 16, 3, 0, 6, 31, 14, 31, 27, 36);
    WinDrawLine(141, 25, 152, 21);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    WinInvertChars("fjord", 5, -3, 153);
    WinCopyRectangle(windows[0], windows[0], box(143, 91, 6, 15), 133, 155, 6);
    WinSetDrawWindow(windows[2]);
    WinFillRectangle(box(28, 42, 45, 17), 0);
    told(13);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    WinCopyRectangle(windows[2], windows[0], box(18, 3, 22, 8), 84, 79, 4);
    WinSetDrawWindow(windows[2]);
    saved(22, 25, 32, 8, 0, 68, 50, 16, 38, 17, 26);
    saved(126, 49, 16, 57, 1, 72, 156, 10, 7, 140, 36);
    WinDrawRectangleFrame(roundFrame, box(22, 41, 0, 6));
    WinDrawChars("Rather a long text it is, too long", 30, 52, 39);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[1]);
    bitmap(10007, 31, 30);
    WinSetClip(box(53, 1, 51, 3));
    told(14);
    WinFillRectangle(box(56, -8, 7, 1), 0);
    WinSetDrawWindow(windows[0]);
    WinEraseLine(152, 110, 152, 107);
    WinSetDrawWindow(windows[0]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    saved(145, 71, 14, 23, 2, 166, 87, 127, 72, 164, 56);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[2]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    WinSetDrawWindow(windows[0]);
    WinDrawRectangleFrame(noFrame, box(129, 105, 51, 22));
    WinDrawRectangleFrame(noFrame, box(-5, 91, 36, 152));
    told(15);
    behind(15, 72, 45);
    bitmap(10005, 61, 39);
    saved(53, 118, 3, 19, 2, 24, 77, 75, 23, 70, 104);
    WinEraseChars("gypsy quay", 10, 44, 20);
    WinSetDrawWindow(windows[0]);
    WinInvertChars("fjord", 1, 117, 117);
    saved(9, 42, 128, 65, 0, 39, 132, 124, 140, 15, 39);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    WinFillRectangle(box(88, 125, 87, 63), 10);
    WinResetClip();
    told(16);
    WinEraseChars("Rather a long text it is, too long", 3, 138, 4);
    saved(100, 68, 48, 46, 1, 4, 132, 103, 132, 83, 83);
    saved(4, 27, 32, 6, 1, 49, -11, 38, 21, 9, 40);
    saved(23, 24, 3, 11, 1, 61, 25, 9, 8, 40, 8);
    WinInvertLine(-2, 42, 8, 42);
    WinSetDrawWindow(windows[0]);
    saved(94, 9, 9, 64, 1, 91, 69, 108, 93, 99, 24);
    saved(35, 23, 16, 5, 0, 67, -7, 2, 4, 28, 9);
    WinInvertRectangleFrame(boldRoundFrame, box(110, 0, 78, 53));
    told(17);
    WinDrawRectangle(box(63, 120, 7, 5), 0);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    WinSetDrawWindow(windows[1]);
    WinDrawGrayLine(30, 47, 30, 19);
    WinFillRectangle(box(-7, -12, 1, 8), 0);
    WinSetDrawWindow(windows[1]);
    WinDrawRectangleFrame(popupFrame, box(24, 3, 24, 21));
    WinSetDrawWindow(windows[2]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    WinSetDrawWindow(windows[2]);
    WinSetClip(box(61, 43, 44, 22));
    told(18);
    saved(50, 34, 9, 5, 1, 65, 52, 58, 39, 30, 52);
    saved(44, 20, 3, 13, 1, 46, 17, 15, 33, 27, 7);
    saved(21, 9, 4, 7, 2, -11, 4, 48, 4, 6, 10);
    WinSetDrawWindow(windows[2]);
    WinCopyRectangle(windows[0], windows[2], box(46, 129, 96, 19), -4, 4, 5);
    WinDrawRectangleFrame(roundFrame, box(25, 36, 68, 30));
    saved(26, 9, 16, 24, 0, 65, -7, 29, 16, 25, 17);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    WinEraseRectangleFrame(simpleFrame, box(137, 153, 141, 71));
    told(19);
    behind(19, 72, 45);
    WinDrawRectangle(box(143, 152, 68, 112), 3);
    WinDrawRectangleFrame(simpleFrame, box(119, 118, 4, 0));
    saved(4, 2, 144, 55, 1, 96, 171, 17, 15, -4, -1);
    WinCopyRectangle(windows[2], windows[1], box(57, 2, 6, 21), 58, 21, 3);
    WinSetDrawWindow(windows[2]);
    WinInvertChars("gypsy quay", 3, 11, 52);
    WinSetDrawWindow(windows[1]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[1]);
    WinSetDrawWindow(windows[0]);
    WinCopyRectangle(windows[1], windows[0], box(45, 8, 9, 14), 18, 2, 6);
    WinSetDrawWindow(windows[0]);
    saved(98, 22, 16, 63, 1, 52, 37, 92, 117, 99, 13);
    told(20);
    saved(48, 26, 6, 7, 1, 2, 3, 6, 4, 51, 28);
    WinEraseChars("W", 1, 48, 20);
    WinSetDrawWindow(windows[0]);
    saved(19, 109, 32, 36, 1, 144, 52, 10, 5, 27, 95);
    WinSetClip(box(28, -8, 31, 35));
    saved(21, 20, 8, 6, 1, 34, 20, 23, 33, 3, 17);
    WinCopyRectangle(windows[1], windows[1], box(3, 7, 19, 23), 14, -9, 4);
    WinSetDrawWindow(windows[0]);
    saved(146, 130, 9, 29, 2, 22, 45, 69, 37, 164, 144);
    saved(26, 14, 10, 5, 0, 44, 53, 66, 23, 7, 4);
    told(21);
    WinEraseRectangleFrame(dialogFrame, box(35, 0, 22, 157));
    WinDrawLine(142, 75, 43, 68);
    saved(81, 146, 12, 8, 1, 115, 131, 125, 18, 87, 130);
    saved(31, 13, 1, 10, 0, 29, -11, 21, 15, 51, 11);
    WinSetDrawWindow(windows[1]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[1]);
    saved(28, 4, 16, 31, 2, 10, 8, 1, 6, 23, -14);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[2]);
    told(22);
    saved(11, 28, 48, 12, 0, -6, 35, 57, 16, 1, 16);
    WinCopyRectangle(windows[2], windows[0], box(7, 28, 21, 17), -1, 81, 1);
    saved(59, 141, 80, 14, 1, 107, 19, 36, 44, 68, 153);
    WinInvertLine(9, 21, 31, -5);
    WinDrawRectangle(box(67, 44, 53, 35), 3);
    WinFillRectangle(box(0, 22, 29, 26), 7);
    WinSetDrawWindow(windows[2]);
    saved(23, 1, 32, 4, 2, 45, 50, 45, 12, 7, 16);
    WinSetDrawWindow(windows[1]);
    saved(26, 14, 11, 17, 0, 44, 9, 7, 25, 16, 19);
    told(23);
    behind(23, 72, 45);

    alertsClose();
    probeEnd();
    return 0;
}
