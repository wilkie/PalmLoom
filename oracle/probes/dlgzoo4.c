/*
 * Bits saved and put back under clips in one window or another, among
 * drawing calls made in a pseudo-random order, seed 4: lines, rectangles,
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
    windows[2] = WinCreateOffscreenWindow(53, 80, screenFormat, &error);
    WinSetDrawWindow(windows[2]);
    WinEraseWindow();

    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    WinSetDrawWindow(windows[0]);
    saved(70, 44, 14, 34, 0, 90, 128, 16, 57, 51, 40);
    saved(99, 129, 16, 6, 0, 37, 30, 96, 23, 109, 126);
    WinSetDrawWindow(windows[2]);
    WinSetClip(box(26, -12, 37, 40));
    WinDrawRectangle(box(43, 45, 4, 4), 0);
    WinSetDrawWindow(windows[2]);
    WinResetClip();
    WinSetClip(box(44, 23, 6, 11));
    WinSetDrawWindow(windows[0]);
    WinDrawChars("Rather a long text it is, too long", 19, 169, 46);
    saved(39, 105, 96, 40, 2, -2, 79, 74, 84, 23, 103);
    told(0);
    saved(36, 1, 12, 6, 1, 44, 25, 6, 9, 26, 4);
    WinDrawChars("gypsy quay", 1, 34, 25);
    saved(2, 7, 64, 19, 1, 64, 74, 6, 63, -6, 17);
    WinSetDrawWindow(windows[1]);
    WinSetClip(box(40, 50, 6, 7));
    WinSetDrawWindow(windows[1]);
    WinDrawChars("Rather a long text it is, too long", 21, 20, 19);
    WinSetClip(box(60, 39, 6, 64));
    WinSetClip(box(9, 31, 61, 41));
    saved(61, 40, 4, 3, 1, 22, 31, 64, 10, 80, 28);
    told(1);
    saved(59, 24, 4, 3, 0, 22, 73, 22, 60, 49, 4);
    WinResetClip();
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    WinDrawRectangleFrame(popupFrame, box(23, -2, 134, 3));
    saved(131, 111, 14, 46, 1, 40, 67, 125, 103, 115, 131);
    bitmap(10006, 13, 69);
    bitmap(10004, 10, 78);
    WinCopyRectangle(windows[1], windows[1], box(54, 18, 12, 15), 3, 57, 6);
    told(2);
    WinSetDrawWindow(windows[2]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[2]);
    saved(42, 43, 3, 28, 0, 52, 88, 40, 57, 60, 32);
    saved(23, 19, 96, 46, 1, 147, 33, 96, 51, 26, 19);
    WinSetDrawWindow(windows[0]);
    WinDrawChars("W", 1, 142, -7);
    WinCopyRectangle(windows[2], windows[0], box(42, 38, 7, 39), 7, 17, 1);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    told(3);
    behind(3, 53, 80);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    WinDrawLine(26, 49, 26, 50);
    WinSetDrawWindow(windows[1]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[1]);
    WinInvertChars("W", 1, 80, -2);
    saved(55, 25, 6, 11, 1, 36, 9, 4, 8, 38, 32);
    WinCopyRectangle(windows[0], windows[1], box(141, 2, 16, 137), 23, 74, 1);
    WinResetClip();
    WinResetClip();
    told(4);
    WinDrawRectangleFrame(boldRoundFrame, box(72, 63, 62, 44));
    WinDrawRectangleFrame(dialogFrame, box(72, 77, 5, 8));
    WinSetDrawWindow(windows[2]);
    saved(38, 17, 12, 20, 0, 57, 64, 3, 26, 50, 29);
    WinInvertChars("W", 1, 6, 45);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    WinSetDrawWindow(windows[1]);
    WinResetClip();
    saved(5, 59, 16, 3, 2, -9, 39, 37, 17, -2, 55);
    told(5);
    bitmap(10004, 51, 85);
    WinSetDrawWindow(windows[0]);
    WinDrawRectangleFrame(dialogFrame, box(17, 68, 146, 149));
    saved(41, 43, 96, 28, 0, 34, 161, 0, 9, 24, 33);
    WinEraseChars("12:30 pm", 8, 2, 160);
    WinCopyRectangle(windows[1], windows[0], box(15, 23, 37, 13), 80, 98, 4);
    bitmap(10005, 86, 81);
    WinSetDrawWindow(windows[0]);
    saved(100, 41, 9, 49, 2, 36, 63, 83, 139, 109, 43);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    told(6);
    bitmap(10005, 64, 59);
    WinEraseRectangle(box(64, -10, 2, 49), 0);
    WinSetDrawWindow(windows[1]);
    saved(16, 38, 16, 18, 0, 17, 43, 48, 22, 30, 27);
    WinSetClip(box(38, 114, 31, 19));
    WinSetDrawWindow(windows[2]);
    WinDrawRectangleFrame(noFrame, box(5, 64, 35, 45));
    WinSetClip(box(7, 57, 9, 0));
    WinDrawRectangle(box(55, 76, 4, 18), 1);
    WinInvertRectangle(box(34, -3, 10, 1), 0);
    told(7);
    behind(7, 53, 80);
    WinSetDrawWindow(windows[2]);
    WinDrawLine(13, 10, -12, 25);
    WinSetDrawWindow(windows[2]);
    WinDrawRectangle(box(31, 73, 3, 8), 0);
    WinSetDrawWindow(windows[1]);
    saved(8, 37, 32, 4, 2, 5, 1, 67, 42, 27, 21);
    saved(37, 45, 5, 34, 1, -12, 8, 4, 8, 51, 54);
    WinSetDrawWindow(windows[2]);
    WinResetClip();
    bitmap(10006, 61, 80);
    WinSetDrawWindow(windows[1]);
    bitmap(10006, 28, 78);
    WinSetDrawWindow(windows[0]);
    WinFillRectangle(box(72, 151, 46, 113), 4);
    told(8);
    WinSetDrawWindow(windows[0]);
    saved(98, 61, 32, 57, 2, 155, 163, 58, 63, 105, 59);
    bitmap(10007, 31, 89);
    WinInvertChars("gypsy quay", 6, -7, 59);
    WinSetDrawWindow(windows[1]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[1]);
    WinSetDrawWindow(windows[0]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    WinEraseRectangleFrame(roundFrame, box(89, 14, 88, 97));
    WinFillRectangle(box(82, 46, 42, 110), 5);
    WinCopyRectangle(windows[2], windows[0], box(22, 54, 15, 14), 149, 160, 4);
    told(9);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    WinFillRectangle(box(113, 86, 90, 131), 0);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    WinCopyRectangle(windows[0], windows[0], box(121, 137, 5, 18), 2, 159, 4);
    WinSetDrawWindow(windows[0]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    WinInvertChars("fjord", 3, 91, 135);
    told(10);
    WinSetDrawWindow(windows[1]);
    WinFillRectangle(box(78, -5, 50, 9), 1);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[1]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[1]);
    saved(25, 44, 32, 11, 2, 60, 43, 10, 4, 23, 31);
    WinSetDrawWindow(windows[0]);
    WinSetClip(box(29, 165, 140, 34));
    WinSetDrawWindow(windows[2]);
    WinDrawLine(-3, 91, 23, 21);
    WinSetDrawWindow(windows[1]);
    bitmap(10007, 62, 39);
    bitmap(10005, 80, 31);
    told(11);
    behind(11, 53, 80);
    saved(8, 39, 11, 27, 1, -8, 14, 8, 7, 25, 51);
    WinInvertChars("gypsy quay", 8, 45, 34);
    WinInvertChars("fjord", 5, 64, 52);
    WinSetDrawWindow(windows[1]);
    WinCopyRectangle(windows[1], windows[1], box(34, 10, 13, 31), 53, 10, 5);
    WinFillRectangle(box(26, 37, 56, 27), 0);
    WinSetDrawWindow(windows[2]);
    WinEraseRectangle(box(12, 83, 3, 68), 1);
    WinEraseLine(39, 41, 39, 82);
    saved(36, 13, 6, 19, 1, 20, 86, 11, 7, 55, 25);
    told(12);
    WinSetClip(box(7, -4, 5, 36));
    WinSetDrawWindow(windows[1]);
    saved(35, 28, 5, 21, 1, 22, 51, 0, 1, 49, 36);
    WinSetDrawWindow(windows[0]);
    bitmap(10007, 75, 52);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    WinSetDrawWindow(windows[1]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[1]);
    WinResetClip();
    saved(3, 20, 48, 24, 2, 76, 56, 50, 34, 5, 9);
    WinSetDrawWindow(windows[2]);
    saved(41, 53, 9, 6, 2, 35, 64, 4, 6, 46, 47);
    told(13);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    WinSetClip(box(60, 68, 66, 113));
    saved(93, 35, 11, 77, 2, 139, 28, 9, 0, 76, 44);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    saved(29, 21, 6, 15, 2, 50, 11, 10, 5, 37, 13);
    saved(9, 64, 32, 8, 1, 4, 57, 2, 8, 16, 50);
    WinSetDrawWindow(windows[2]);
    WinSetClip(box(26, 9, 47, 37));
    WinDrawRectangleFrame(popupFrame, box(55, 82, 21, 12));
    FrmDrawForm(form);
    WinSetDrawWindow(windows[2]);
    told(14);
    WinFillRectangle(box(2, 52, 19, 77), 4);
    WinSetDrawWindow(windows[1]);
    WinFillRectangle(box(73, 21, 68, 47), 4);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[1]);
    bitmap(10007, 50, 29);
    WinSetClip(box(65, 33, 5, 35));
    FrmDrawForm(form);
    WinSetDrawWindow(windows[1]);
    saved(36, 6, 15, 62, 0, 73, 79, 10, 62, 52, 21);
    WinInvertRectangleFrame(dialogFrame, box(31, 30, 2, 11));
    told(15);
    behind(15, 53, 80);
    saved(54, 18, 48, 114, 1, 10, 96, 117, 74, 74, 30);
    WinCopyRectangle(windows[2], windows[1], box(35, 24, 16, 21), 23, 26, 3);
    WinSetDrawWindow(windows[1]);
    WinCopyRectangle(windows[2], windows[1], box(33, 7, 20, 45), 51, 16, 3);
    WinDrawChars("gypsy quay", 7, 38, 54);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    saved(76, 34, 48, 105, 0, 85, 57, 6, 85, 75, 21);
    saved(49, 47, 32, 94, 0, 15, 48, 6, 6, 45, 63);
    saved(131, 57, 16, 51, 2, 151, 118, 8, 73, 129, 64);
    told(16);
    WinEraseChars("gypsy quay", 9, -4, 43);
    WinCopyRectangle(windows[1], windows[2], box(4, 9, 45, 13), 4, 65, 6);
    bitmap(10004, 22, 0);
    WinSetClip(box(-11, 1, 1, 6));
    WinDrawLine(4, 35, 60, 51);
    saved(17, 62, 12, 4, 0, 64, 76, 31, 68, 1, 63);
    WinSetDrawWindow(windows[2]);
    WinEraseChars("12:30 pm", 7, 61, 88);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    told(17);
    WinSetDrawWindow(windows[0]);
    WinInvertRectangle(box(88, 45, 66, 71), 0);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    saved(74, 126, 64, 27, 1, 31, 95, 90, 130, 94, 132);
    WinFillRectangle(box(73, 9, 7, 2), 1);
    WinSetClip(box(-11, 55, 47, 55));
    WinDrawChars("W", 1, 36, 55);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[1]);
    WinDrawChars("12:30 pm", 5, 13, 3);
    told(18);
    WinCopyRectangle(windows[2], windows[1], box(2, 5, 16, 42), 15, 64, 1);
    saved(21, 43, 16, 3, 1, -8, 75, 9, 5, 30, 39);
    bitmap(10006, 51, 22);
    WinSetDrawWindow(windows[2]);
    saved(22, 23, 16, 35, 2, 17, -9, 3, 20, 10, 34);
    WinSetDrawWindow(windows[0]);
    WinDrawChars("12:30 pm", 1, 157, 154);
    saved(103, 71, 16, 64, 2, 69, 41, 3, 9, 84, 78);
    saved(31, 9, 16, 56, 2, 52, -5, 13, 17, 40, 17);
    WinSetDrawWindow(windows[2]);
    bitmap(10005, 19, 13);
    told(19);
    behind(19, 53, 80);
    WinSetDrawWindow(windows[1]);
    saved(59, 16, 5, 38, 1, 28, 54, 11, 4, 40, 32);
    saved(52, 44, 5, 14, 0, 74, 52, 3, 6, 36, 42);
    WinSetDrawWindow(windows[2]);
    WinSetClip(box(7, 3, 26, 8));
    saved(36, 15, 9, 7, 0, 15, -11, 10, 34, 36, -1);
    WinInvertRectangleFrame(roundFrame, box(146, 109, 9, 10));
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    WinSetDrawWindow(windows[2]);
    saved(11, 68, 10, 3, 1, 39, 39, 6, 7, 0, 64);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[1]);
    told(20);
    WinFillRectangle(box(29, 60, 5, 9), 0);
    WinDrawChars("fjord", 5, 60, 15);
    WinDrawGrayLine(60, -4, 56, 19);
    saved(53, 26, 1, 33, 1, 52, 38, 21, 24, 55, 41);
    WinSetDrawWindow(windows[0]);
    WinInvertRectangleFrame(simpleFrame, box(148, 92, 2, 10));
    WinSetDrawWindow(windows[2]);
    WinSetClip(box(-12, 22, 10, 11));
    WinSetDrawWindow(windows[2]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    WinFillRectangle(box(29, -7, 4, 4), 0);
    told(21);
    WinFillRectangle(box(31, 0, 30, 42), 0);
    WinSetDrawWindow(windows[1]);
    saved(10, 6, 48, 40, 2, 48, 13, 47, 31, 4, 10);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[2]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    WinSetDrawWindow(windows[1]);
    WinResetClip();
    WinInvertChars("gypsy quay", 9, 15, 24);
    WinResetClip();
    WinInvertChars("Rather a long text it is, too long", 18, 11, 63);
    told(22);
    saved(4, 47, 48, 5, 2, 8, 17, 57, 35, 3, 32);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[2]);
    saved(39, 41, 12, 9, 2, 36, -1, 8, 7, 56, 22);
    WinInvertRectangle(box(60, 21, 23, 75), 2);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    WinDrawRectangleFrame(popupFrame, box(64, 51, 48, 6));
    saved(2, 18, 32, 7, 2, 28, 90, 10, 1, -18, 33);
    saved(18, 7, 11, 29, 1, 53, -7, 11, 5, 22, 17);
    told(23);
    behind(23, 53, 80);

    alertsClose();
    probeEnd();
    return 0;
}
