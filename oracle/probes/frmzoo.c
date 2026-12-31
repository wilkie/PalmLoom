/*
 * 6 pairs of forms, their size, frame, title and objects made in a
 * pseudo-random order, seed 1: the first drawn and given 7 changes, the
 * second over it the same, and it erased: an object hidden, shown or
 * placed, a label or title copied, the form moved or drawn, a tap. After
 * each the object's bounds, the form's, the events a tap gave; and the
 * screen by hash (picture.h).
 */

#include "probe.h"
#include "picture.h"

static FormType *forms[2];
static FormType *form;
static UInt16 step;
static Char seen[100];
static Char title[3][20] = {"Other", "", "Rather too long"};

static Char *put(Char *p, Int32 n)
{
    p = probeNumber(p, n);
    *p++ = ' ';
    *p = 0;
    return p;
}

static void events(void)
{
    EventType e;
    Char *p = seen;

    *p = 0;
    do {
        EvtGetEvent(&e, 3);
        if (e.eType != nilEvent && p < seen + 80) {
            p = put(p, e.eType);
            if (e.eType == penDownEvent || e.eType == penUpEvent) {
                p = put(p, e.screenX);
                p = put(p, e.screenY);
            }
        }
        if (e.eType != nilEvent)
            FrmHandleEvent(form, &e);
    } while (e.eType != nilEvent);
}

static void told(const Char *what, UInt16 index)
{
    RectangleType r;
    Char *p = probeResult;
    Char name[24];

    if (index < FrmGetNumberOfObjects(form)) {
        FrmGetObjectBounds(form, index, &r);
        p = put(put(put(put(p, r.topLeft.x), r.topLeft.y), r.extent.x), r.extent.y);
    }
    FrmGetFormBounds(form, &r);
    p = put(put(put(put(p, r.topLeft.x), r.topLeft.y), r.extent.x), r.extent.y);
    StrCopy(p, seen);
    StrPrintF(name, "%d %s %d", step++, what, index);
    probe("form", name, probeResult);
    picture(name);
}

static void change(const Char *what, UInt16 index, Int16 a, Int16 b)
{
    RectangleType r;

    seen[0] = 0;
    switch (what[0]) {
    case 'h':
        FrmHideObject(form, index);
        break;
    case 's':
        FrmShowObject(form, index);
        break;
    case 'l': {
        const Char *was = FrmGetLabel(form, FrmGetObjectId(form, index));
        Char text[40];

        StrNCopy(text, "xyzw abcdefghijklmnopqrstuv", StrLen(was));
        text[a % (StrLen(was) + 1)] = 0;
        FrmCopyLabel(form, FrmGetObjectId(form, index), text);
        break;
    }
    case 't':
        if (what[1] == 'i') {
            FrmSetTitle(form, title[index]);
        } else {
            Char args[24];

            FrmGetFormBounds(form, &r);
            StrPrintF(args, "tap %d %d", r.topLeft.x + a, r.topLeft.y + b);
            probe("pen", args, "50");
            SysTaskDelay(12);
        }
        break;
    case 'p':
        FrmSetObjectPosition(form, index, a, b);
        FrmShowObject(form, index);
        break;
    case 'm':
        WinSetDrawWindow(FrmGetWindowHandle(form));
        WinGetWindowBounds(&r);
        r.topLeft.x = a / 4;
        r.topLeft.y = b / 4;
        if (r.topLeft.x + r.extent.x > 160)
            r.extent.x = 160 - r.topLeft.x;
        if (r.topLeft.y + r.extent.y > 160)
            r.extent.y = 160 - r.topLeft.y;
        WinSetWindowBounds(FrmGetWindowHandle(form), &r);
        /* Its clip is as it was till then, and drawing past the display's
         * right edge would go on in the next row. */
        WinResetClip();
        FrmDrawForm(form);
        break;
    case 'd':
        FrmDrawForm(form);
        break;
    }
    events();
    told(what, index);
}

static void open(UInt16 which, UInt16 id)
{
    form = forms[which] = FrmInitForm(id);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    events();
    told("open", 0);
}

static void leave(UInt16 which)
{
    FrmEraseForm(forms[which]);
    FrmDeleteForm(forms[which]);
    form = NULL;
    if (which) {
        form = forms[0];
        FrmSetActiveForm(form);
        events();
        told("back", 0);
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    open(0, 2000);
    change("tap", 5, 100, 43);
    change("draw", 2, 58, 3);
    change("draw", 2, 59, 103);
    change("title", 1, 90, 117);
    change("draw", 6, 1, 98);
    change("draw", 6, 33, 132);
    change("show", 5, 109, 14);
    open(1, 2100);
    change("draw", 3, 36, 70);
    change("draw", 1, 26, 62);
    change("place", 2, 22, 0);
    change("draw", 4, 21, 58);
    change("hide", 4, 14, 81);
    change("draw", 1, 37, 23);
    change("draw", 0, 16, 4);
    leave(1);
    change("hide", 6, 21, 4);
    change("hide", 4, 71, 63);
    leave(0);
    open(0, 2200);
    change("move", 5, 2, 41);
    change("place", 5, 36, 2);
    change("show", 2, 41, 103);
    change("show", 5, 43, 54);
    change("label", 2, 86, 12);
    change("draw", 4, 44, 87);
    change("move", 5, 68, 30);
    open(1, 2300);
    change("tap", 1, 5, 10);
    change("show", 2, 21, 27);
    change("title", 1, 76, 64);
    change("title", 1, 43, 14);
    change("tap", 2, 91, 62);
    change("tap", 2, 70, 13);
    change("hide", 3, 52, 9);
    leave(1);
    change("show", 4, 16, 43);
    change("tap", 1, 75, 100);
    leave(0);
    open(0, 2400);
    change("hide", 3, 23, 62);
    change("hide", 2, 62, 102);
    change("label", 1, 18, 19);
    change("tap", 1, 2, 74);
    change("move", 3, 120, 39);
    change("draw", 1, 83, 19);
    change("tap", 5, 44, 45);
    open(1, 2500);
    change("show", 1, 52, 110);
    change("label", 2, 6, 90);
    change("tap", 4, 18, 16);
    change("show", 1, 34, 116);
    change("hide", 5, 49, 40);
    change("tap", 4, 58, 70);
    change("tap", 5, 13, 22);
    leave(1);
    change("place", 3, 40, 12);
    change("tap", 6, 63, 64);
    leave(0);
    open(0, 2600);
    change("draw", 1, 93, 5);
    change("hide", 4, 103, 32);
    change("hide", 5, 34, 94);
    change("show", 0, 124, 78);
    change("tap", 5, 89, 10);
    change("show", 3, 124, 48);
    change("place", 3, 21, 41);
    open(1, 2700);
    change("show", 4, 62, 54);
    change("place", 1, 52, 30);
    change("hide", 6, 35, 63);
    change("tap", 4, 0, 48);
    change("move", 5, 2, 7);
    change("tap", 6, 31, 66);
    change("show", 2, 36, 37);
    leave(1);
    change("show", 4, 34, 39);
    change("label", 4, 106, 87);
    leave(0);
    open(0, 2800);
    change("hide", 1, 99, 77);
    change("draw", 0, 33, 102);
    change("place", 5, 87, 69);
    change("show", 2, 59, 106);
    change("move", 2, 21, 59);
    change("hide", 4, 34, 65);
    change("tap", 0, 75, 54);
    open(1, 2900);
    change("title", 1, 4, 84);
    change("show", 1, 32, 90);
    change("tap", 2, 5, 51);
    change("tap", 6, 17, 77);
    change("show", 3, 33, 26);
    change("title", 0, 17, 8);
    change("draw", 6, 42, 47);
    leave(1);
    change("draw", 3, 71, 94);
    change("show", 0, 38, 83);
    leave(0);
    open(0, 3000);
    change("tap", 3, 73, 50);
    change("show", 3, 38, 7);
    change("place", 0, 37, 138);
    change("tap", 0, 97, 65);
    change("hide", 1, 118, 77);
    change("hide", 0, 15, 134);
    change("hide", 1, 70, 30);
    open(1, 3100);
    change("hide", 3, 24, 3);
    change("tap", 3, 16, 95);
    change("tap", 2, 24, 84);
    change("place", 3, 42, 80);
    change("label", 2, 31, 31);
    change("tap", 0, 75, 22);
    change("place", 2, 71, 81);
    leave(1);
    change("hide", 4, 90, 140);
    change("draw", 3, 51, 137);
    leave(0);

    probeEnd();
    return 0;
}
