/*
 * Bits saved and put back under clips in one window or another, among
 * drawing calls made in a pseudo-random order, seed 2: lines, rectangles,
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
    windows[2] = WinCreateOffscreenWindow(50, 76, screenFormat, &error);
    WinSetDrawWindow(windows[2]);
    WinEraseWindow();

    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    bitmap(10007, 159, 66);
    WinEraseLine(118, 83, 81, 107);
    bitmap(10005, 122, 30);
    saved(151, 90, 6, 58, 0, 80, 119, 47, 115, 156, 99);
    saved(116, 118, 16, 37, 2, 51, 113, 128, 129, 131, 127);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[2]);
    WinInvertRectangle(box(-3, 31, 13, 14), 5);
    told(0);
    WinFillRectangle(box(1, 84, 18, 32), 0);
    WinDrawRectangleFrame(simpleFrame, box(-8, -5, 12, 32));
    WinSetDrawWindow(windows[2]);
    WinDrawLine(-10, 35, -10, 63);
    WinSetDrawWindow(windows[0]);
    saved(114, 141, 32, 3, 1, -11, 76, 29, 74, 119, 160);
    WinEraseLine(48, 16, 45, 4);
    WinInvertChars("gypsy quay", 1, 6, 31);
    WinSetDrawWindow(windows[0]);
    WinCopyRectangle(windows[2], windows[0], box(28, 9, 9, 11), 12, 104, 4);
    WinSetDrawWindow(windows[2]);
    WinEraseChars("gypsy quay", 7, 34, 20);
    told(1);
    WinSetDrawWindow(windows[2]);
    WinDrawChars("W", 1, -1, 18);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    WinSetDrawWindow(windows[2]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[2]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    WinDrawLine(-10, 45, 24, -9);
    WinSetDrawWindow(windows[1]);
    saved(7, 16, 8, 4, 0, 12, 2, 26, 30, 26, 17);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    told(2);
    WinInvertRectangleFrame(dialogFrame, box(63, 89, 7, 9));
    WinDrawRectangleFrame(dialogFrame, box(12, 6, 140, 38));
    saved(112, 44, 32, 37, 0, 153, -3, 4, 6, 101, 58);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    WinSetDrawWindow(windows[1]);
    saved(32, 3, 8, 18, 1, 6, 47, 2, 39, 28, 9);
    WinCopyRectangle(windows[2], windows[1], box(39, 24, 7, 43), 48, 34, 3);
    WinEraseChars("gypsy quay", 4, -11, 28);
    WinResetClip();
    told(3);
    behind(3, 50, 76);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[1]);
    WinInvertRectangleFrame(roundFrame, box(10, 47, 5, 23));
    saved(11, 25, 16, 5, 0, 30, 46, 33, 30, 1, 36);
    WinEraseLine(106, 160, 81, 160);
    WinSetDrawWindow(windows[2]);
    saved(4, 33, 16, 20, 1, 27, 51, 31, 69, 3, 38);
    WinDrawGrayRectangleFrame(simpleFrame, box(-1, 14, 34, 10));
    WinSetDrawWindow(windows[1]);
    saved(23, 13, 11, 12, 0, 17, 23, 1, 1, 24, 22);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    told(4);
    WinSetDrawWindow(windows[1]);
    bitmap(10006, 29, 8);
    WinSetDrawWindow(windows[0]);
    saved(71, 128, 64, 21, 2, 47, 56, 97, 103, 76, 148);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[2]);
    WinDrawChars("gypsy quay", 6, 33, 44);
    WinSetDrawWindow(windows[0]);
    saved(138, 72, 16, 82, 0, 154, 99, 5, 3, 141, 72);
    WinSetDrawWindow(windows[1]);
    saved(5, 21, 13, 8, 2, 0, 6, 22, 17, 0, 40);
    WinSetDrawWindow(windows[1]);
    WinDrawChars("Rather a long text it is, too long", 22, -5, 6);
    WinInvertRectangleFrame(popupFrame, box(38, 17, 26, 31));
    told(5);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[1]);
    WinSetDrawWindow(windows[2]);
    WinEraseRectangleFrame(boldRoundFrame, box(4, 3, 44, 65));
    FrmDrawForm(form);
    WinSetDrawWindow(windows[2]);
    WinSetDrawWindow(windows[2]);
    WinDrawLine(47, -6, 5, -6);
    WinDrawLine(-12, 54, -12, 57);
    saved(33, 64, 6, 9, 0, -6, 66, 6, 5, 22, 84);
    saved(80, 76, 13, 72, 0, 32, 84, 5, 6, 90, 73);
    WinDrawChars("gypsy quay", 4, 113, 59);
    told(6);
    WinSetDrawWindow(windows[2]);
    WinEraseRectangle(box(-7, 70, 0, 11), 0);
    bitmap(10004, 28, -8);
    saved(33, 8, 14, 54, 2, 47, 68, 14, 21, 15, 17);
    saved(34, 50, 7, 14, 0, 3, 69, 18, 3, 24, 58);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    saved(25, 3, 8, 51, 1, 156, 135, 79, 54, 8, 3);
    WinResetClip();
    told(7);
    behind(7, 50, 76);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[1]);
    saved(37, 25, 9, 14, 0, 18, 7, 15, 13, 30, 40);
    WinSetDrawWindow(windows[2]);
    WinEraseChars("12:30 pm", 7, 19, 5);
    WinInvertRectangleFrame(popupFrame, box(36, 24, 3, 0));
    WinInvertChars("Rather a long text it is, too long", 34, -6, 37);
    saved(1, 3, 16, 6, 0, 51, 62, 7, 11, -10, -4);
    WinDrawRectangleFrame(roundFrame, box(125, 0, 76, 27));
    saved(87, 24, 32, 28, 2, -4, 67, 69, 122, 89, 27);
    told(8);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[2]);
    WinSetDrawWindow(windows[2]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    WinSetDrawWindow(windows[0]);
    bitmap(10006, 29, 145);
    WinSetDrawWindow(windows[0]);
    WinDrawChars("fjord", 2, 51, 132);
    WinSetDrawWindow(windows[0]);
    WinCopyRectangle(windows[0], windows[0], box(134, 132, 17, 13), 14, -11, 3);
    bitmap(10007, 20, 27);
    saved(37, 5, 32, 48, 0, 141, 153, 127, 153, 57, 11);
    saved(8, 101, 8, 28, 1, 52, 101, 49, 109, -11, 116);
    told(9);
    WinCopyRectangle(windows[2], windows[1], box(34, 20, 15, 19), 21, 22, 6);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[1]);
    saved(10, 9, 15, 12, 1, 37, 45, 46, 24, 18, 20);
    saved(16, 20, 16, 3, 1, 10, 40, 21, 37, 33, 2);
    WinSetDrawWindow(windows[0]);
    saved(45, 83, 96, 11, 2, 17, -10, 93, 83, 63, 93);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    WinResetClip();
    FrmDrawForm(form);
    WinSetDrawWindow(windows[2]);
    told(10);
    bitmap(10005, 52, 15);
    WinSetClip(box(16, 14, 16, 51));
    WinSetDrawWindow(windows[1]);
    bitmap(10007, 48, 34);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[1]);
    WinSetDrawWindow(windows[0]);
    saved(9, 146, 80, 8, 1, 57, 89, 6, 3, -4, 130);
    WinInvertRectangleFrame(dialogFrame, box(10, 6, 30, 5));
    bitmap(10006, 24, -9);
    saved(19, 6, 16, 13, 0, 13, -7, 30, 4, 13, -13);
    told(11);
    behind(11, 50, 76);
    WinDrawChars("Rather a long text it is, too long", 28, 57, 14);
    WinInvertRectangleFrame(noFrame, box(38, 67, 6, 5));
    WinSetDrawWindow(windows[2]);
    WinDrawChars("gypsy quay", 2, 51, 41);
    WinDrawChars("gypsy quay", 10, 33, 79);
    WinInvertRectangle(box(17, 30, 12, 56), 5);
    WinEraseRectangle(box(51, 71, 12, 68), 0);
    WinDrawChars("gypsy quay", 4, 36, 6);
    saved(29, 13, 11, 15, 0, -3, 56, 9, 65, 31, -1);
    told(12);
    saved(108, 58, 3, 18, 0, 132, 17, 67, 91, 96, 48);
    WinDrawLine(14, 153, 164, 153);
    WinSetDrawWindow(windows[1]);
    saved(19, 26, 16, 8, 1, 28, 7, 4, 4, 17, 31);
    WinSetDrawWindow(windows[1]);
    WinDrawLine(25, 46, 20, 40);
    saved(6, 14, 14, 14, 0, 52, 48, 18, 11, 18, 6);
    WinDrawGrayRectangleFrame(dialogFrame, box(29, 6, 117, 37));
    WinSetDrawWindow(windows[2]);
    WinCopyRectangle(windows[0], windows[2], box(102, 56, 58, 26), -7, 43, 4);
    bitmap(10004, 17, 52);
    told(13);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    WinSetClip(box(90, 119, 14, 15));
    saved(113, 67, 32, 65, 1, 153, -1, 48, 115, 96, 67);
    WinSetDrawWindow(windows[2]);
    WinDrawRectangleFrame(noFrame, box(16, 11, 44, 62));
    WinSetClip(box(41, -4, 38, 20));
    WinDrawRectangleFrame(simpleFrame, box(56, 48, 43, 43));
    WinFillLine(55, -9, 55, 23);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    WinSetDrawWindow(windows[1]);
    WinCopyRectangle(windows[2], windows[1], box(11, 0, 11, 16), 1, 18, 4);
    told(14);
    WinSetDrawWindow(windows[0]);
    WinCopyRectangle(windows[0], windows[0], box(92, 125, 24, 14), 60, 72, 1);
    saved(138, 79, 16, 6, 1, -12, 9, 9, 4, 123, 89);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[1]);
    WinEraseRectangleFrame(simpleFrame, box(56, 11, 15, 40));
    FrmEraseForm(form);
    WinSetDrawWindow(windows[1]);
    WinSetDrawWindow(windows[1]);
    WinDrawGrayLine(27, 43, 27, -12);
    WinSetDrawWindow(windows[1]);
    WinEraseChars("12:30 pm", 1, 52, 16);
    saved(7, 11, 32, 10, 0, -9, 10, 3, 3, 25, -4);
    told(15);
    behind(15, 50, 76);
    WinSetDrawWindow(windows[0]);
    WinCopyRectangle(windows[2], windows[0], box(21, 9, 8, 36), -11, 159, 6);
    saved(126, 29, 16, 38, 1, 17, 31, 22, 109, 130, 23);
    WinFillRectangle(box(16, 13, 29, 8), 2);
    WinSetDrawWindow(windows[1]);
    saved(7, 28, 16, 5, 2, 18, 40, 4, 34, 13, 23);
    saved(27, 4, 16, 18, 2, 9, 76, 1, 0, 9, -13);
    WinEraseRectangleFrame(popupFrame, box(-8, 79, 49, 24));
    saved(3, 28, 14, 44, 1, 8, 1, 16, 1, 16, 39);
    WinSetClip(box(-10, -8, 34, 40));
    told(16);
    WinSetDrawWindow(windows[1]);
    WinDrawChars("fjord", 1, 55, 9);
    WinDrawChars("gypsy quay", 3, -6, 22);
    WinDrawRectangle(box(31, 29, 3, 9), 1);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[1]);
    WinSetDrawWindow(windows[2]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    WinSetDrawWindow(windows[2]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[2]);
    saved(13, 27, 6, 36, 1, 23, 41, 1, 33, 11, 28);
    WinSetDrawWindow(windows[1]);
    saved(18, 20, 16, 19, 2, 26, 11, 10, 17, 27, 27);
    told(17);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[2]);
    WinDrawRectangleFrame(rectangleFrame, box(56, 34, 48, 26));
    saved(15, 55, 32, 9, 2, 21, 79, 0, 10, 19, 60);
    saved(17, 24, 16, 25, 2, 21, 11, 1, 26, 5, 5);
    WinSetDrawWindow(windows[0]);
    WinFillRectangle(box(93, 156, 4, 2), 1);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    WinSetClip(box(146, 45, 61, 128));
    told(18);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    WinSetDrawWindow(windows[0]);
    WinDrawRectangleFrame(popupFrame, box(31, 75, 137, 58));
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    saved(46, 59, 64, 42, 2, 165, 119, 39, 117, 52, 57);
    WinSetClip(box(23, 34, 44, 5));
    saved(37, 30, 11, 37, 0, 57, 15, 44, 18, 17, 44);
    bitmap(10007, 112, -11);
    WinSetDrawWindow(windows[2]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    told(19);
    behind(19, 50, 76);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[2]);
    WinSetDrawWindow(windows[1]);
    WinSetClip(box(-6, 0, 7, 7));
    WinResetClip();
    WinDrawRectangleFrame(popupFrame, box(23, 11, 41, 33));
    FrmEraseForm(form);
    WinSetDrawWindow(windows[1]);
    saved(21, 6, 5, 34, 2, -12, 43, 41, 30, 26, 24);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[2]);
    saved(38, 32, 10, 43, 2, 10, 19, 26, 42, 53, 41);
    told(20);
    WinSetClip(box(41, 41, 9, 68));
    WinSetDrawWindow(windows[0]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    saved(36, 26, 15, 48, 0, -11, -6, 155, 39, 29, 18);
    WinSetDrawWindow(windows[0]);
    saved(9, 134, 64, 8, 0, 49, 74, 11, 10, 24, 129);
    saved(124, 133, 3, 6, 2, 49, 164, 13, 137, 119, 118);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[2]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    saved(37, 62, 5, 3, 0, 44, 49, 20, 17, 18, 69);
    told(21);
    WinInvertChars("Rather a long text it is, too long", 10, 69, 0);
    WinSetDrawWindow(windows[2]);
    saved(37, 20, 12, 3, 1, 3, -4, 3, 0, 39, 5);
    WinCopyRectangle(windows[1], windows[1], box(16, 21, 6, 19), 46, 9, 4);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[1]);
    saved(34, 10, 5, 9, 1, 34, 34, 31, 33, 23, -9);
    saved(26, 20, 9, 11, 1, 4, 39, 8, 33, 8, 19);
    WinInvertChars("12:30 pm", 7, -4, -3);
    WinDrawLine(44, -8, 19, 19);
    told(22);
    saved(30, 4, 5, 32, 0, 26, 7, 7, 3, 25, 0);
    WinDrawGrayLine(-8, 0, 76, 0);
    WinSetDrawWindow(windows[1]);
    WinDrawGrayLine(39, -10, 39, 30);
    saved(19, 3, 9, 21, 2, 25, 29, 46, 35, 34, 9);
    saved(35, 63, 2, 13, 2, 24, 72, 10, 2, 31, 72);
    WinEraseChars("fjord", 1, 56, 62);
    saved(29, 42, 12, 26, 1, 41, 68, 3, 7, 9, 57);
    WinResetClip();
    told(23);
    behind(23, 50, 76);

    alertsClose();
    probeEnd();
    return 0;
}
