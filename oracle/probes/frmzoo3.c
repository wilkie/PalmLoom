/*
 * 6 pairs of forms, their size, frame, title and objects made in a
 * pseudo-random order, seed 3: the first drawn and given 7 changes, the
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
    change("tap", 5, 11, 96);
    change("tap", 6, 84, 141);
    change("draw", 3, 60, 9);
    change("hide", 3, 19, 27);
    change("draw", 5, 8, 50);
    change("label", 4, 67, 39);
    change("hide", 6, 86, 80);
    open(1, 2100);
    change("show", 2, 48, 48);
    change("draw", 3, 49, 82);
    change("tap", 4, 13, 79);
    change("label", 4, 55, 81);
    change("tap", 5, 30, 119);
    change("place", 2, 33, 66);
    change("draw", 2, 43, 1);
    leave(1);
    change("tap", 4, 80, 5);
    change("tap", 4, 34, 15);
    leave(0);
    open(0, 2200);
    change("show", 6, 8, 116);
    change("tap", 6, 132, 73);
    change("title", 2, 58, 17);
    change("hide", 3, 62, 11);
    change("tap", 1, 131, 50);
    change("tap", 4, 12, 3);
    change("tap", 4, 30, 43);
    open(1, 2300);
    change("label", 5, 30, 2);
    change("draw", 5, 52, 6);
    change("hide", 5, 43, 16);
    change("draw", 3, 61, 7);
    change("show", 3, 25, 15);
    change("hide", 5, 21, 30);
    change("show", 3, 105, 0);
    leave(1);
    change("tap", 4, 102, 12);
    change("show", 3, 68, 158);
    leave(0);
    open(0, 2400);
    change("hide", 2, 87, 31);
    change("hide", 1, 123, 72);
    change("label", 5, 22, 9);
    change("draw", 5, 135, 61);
    change("draw", 1, 25, 141);
    change("draw", 1, 83, 144);
    change("hide", 2, 61, 46);
    open(1, 2500);
    change("show", 5, 58, 39);
    change("place", 5, 32, 23);
    change("place", 4, 44, 35);
    change("hide", 3, 48, 32);
    change("place", 1, 20, 26);
    change("tap", 5, 74, 43);
    change("tap", 4, 61, 9);
    leave(1);
    change("place", 6, 38, 41);
    change("move", 1, 123, 132);
    leave(0);
    open(0, 2600);
    change("hide", 3, 110, 28);
    change("draw", 4, 64, 24);
    change("tap", 5, 95, 94);
    change("label", 4, 67, 27);
    change("tap", 3, 134, 29);
    change("move", 6, 130, 90);
    change("tap", 1, 75, 144);
    open(1, 2700);
    change("show", 6, 82, 38);
    change("title", 0, 113, 116);
    change("draw", 1, 18, 84);
    change("tap", 6, 83, 107);
    change("label", 5, 82, 47);
    change("move", 4, 39, 45);
    change("hide", 6, 13, 46);
    leave(1);
    change("draw", 5, 100, 91);
    change("label", 1, 69, 98);
    leave(0);
    open(0, 2800);
    change("show", 5, 129, 19);
    change("draw", 4, 4, 86);
    change("title", 0, 88, 34);
    change("hide", 5, 20, 87);
    change("hide", 2, 51, 111);
    change("show", 6, 124, 80);
    change("hide", 1, 104, 19);
    open(1, 2900);
    change("tap", 2, 20, 50);
    change("move", 4, 8, 68);
    change("show", 4, 83, 62);
    change("hide", 3, 59, 58);
    change("place", 6, 56, 23);
    change("hide", 4, 32, 46);
    change("move", 3, 67, 46);
    leave(1);
    change("place", 5, 57, 0);
    change("label", 2, 94, 36);
    leave(0);
    open(0, 3000);
    change("tap", 2, 100, 22);
    change("show", 2, 105, 29);
    change("place", 4, 85, 137);
    change("place", 5, 44, 98);
    change("draw", 4, 47, 92);
    change("move", 3, 58, 113);
    change("move", 5, 88, 68);
    open(1, 3100);
    change("draw", 1, 38, 99);
    change("hide", 3, 9, 43);
    change("hide", 5, 29, 23);
    change("tap", 5, 6, 81);
    change("tap", 1, 41, 14);
    change("hide", 4, 28, 119);
    change("tap", 5, 21, 94);
    leave(1);
    change("hide", 0, 49, 102);
    change("draw", 0, 79, 28);
    leave(0);

    probeEnd();
    return 0;
}
