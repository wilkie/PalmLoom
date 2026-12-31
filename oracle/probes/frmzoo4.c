/*
 * 6 pairs of forms, their size, frame, title and objects made in a
 * pseudo-random order, seed 4: the first drawn and given 7 changes, the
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
    change("tap", 5, 60, 31);
    change("show", 3, 74, 117);
    change("hide", 1, 91, 21);
    change("tap", 3, 83, 4);
    change("label", 3, 82, 39);
    change("place", 6, 19, 75);
    change("show", 5, 113, 74);
    open(1, 2100);
    change("label", 1, 48, 76);
    change("draw", 1, 1, 46);
    change("move", 0, 21, 46);
    change("hide", 2, 12, 56);
    change("place", 1, 26, 14);
    change("hide", 0, 7, 94);
    change("tap", 1, 19, 77);
    leave(1);
    change("draw", 1, 125, 149);
    change("title", 2, 9, 31);
    leave(0);
    open(0, 2200);
    change("move", 4, 67, 112);
    change("hide", 0, 4, 28);
    change("draw", 3, 32, 35);
    change("draw", 0, 10, 133);
    change("label", 0, 44, 19);
    change("draw", 0, 58, 97);
    change("label", 1, 49, 59);
    open(1, 2300);
    change("place", 4, 12, 9);
    change("tap", 1, 46, 65);
    change("place", 4, 56, 8);
    change("show", 6, 38, 119);
    change("place", 4, 15, 102);
    change("show", 5, 47, 111);
    change("show", 2, 19, 41);
    leave(1);
    change("draw", 3, 33, 138);
    change("tap", 0, 21, 1);
    leave(0);
    open(0, 2400);
    change("show", 2, 83, 137);
    change("draw", 5, 115, 102);
    change("place", 4, 80, 72);
    change("place", 3, 3, 64);
    change("draw", 1, 117, 143);
    change("draw", 4, 103, 99);
    change("hide", 4, 39, 130);
    open(1, 2500);
    change("move", 0, 80, 44);
    change("hide", 4, 11, 33);
    change("show", 3, 81, 61);
    change("hide", 4, 19, 30);
    change("hide", 0, 16, 6);
    change("place", 1, 74, 33);
    change("draw", 0, 31, 20);
    leave(1);
    change("show", 0, 8, 81);
    change("hide", 0, 69, 15);
    leave(0);
    open(0, 2600);
    change("tap", 1, 9, 77);
    change("draw", 3, 121, 122);
    change("hide", 3, 45, 91);
    change("move", 1, 63, 4);
    change("tap", 2, 18, 43);
    change("show", 5, 78, 14);
    change("draw", 5, 0, 9);
    open(1, 2700);
    change("tap", 2, 17, 39);
    change("tap", 1, 2, 0);
    change("tap", 4, 9, 13);
    change("show", 3, 47, 47);
    change("label", 3, 54, 24);
    change("tap", 6, 25, 2);
    change("place", 2, 31, 4);
    leave(1);
    change("draw", 5, 76, 71);
    change("hide", 6, 53, 90);
    leave(0);
    open(0, 2800);
    change("show", 2, 91, 56);
    change("show", 3, 93, 146);
    change("tap", 2, 88, 98);
    change("draw", 3, 28, 57);
    change("title", 0, 47, 136);
    change("hide", 1, 30, 48);
    change("tap", 3, 82, 138);
    open(1, 2900);
    change("hide", 4, 39, 102);
    change("place", 6, 20, 17);
    change("tap", 4, 59, 44);
    change("hide", 3, 57, 89);
    change("move", 2, 3, 95);
    change("tap", 6, 53, 27);
    change("title", 2, 37, 76);
    leave(1);
    change("hide", 1, 123, 41);
    change("draw", 6, 15, 46);
    leave(0);
    open(0, 3000);
    change("hide", 0, 0, 37);
    change("draw", 4, 108, 8);
    change("draw", 0, 86, 85);
    change("tap", 1, 51, 65);
    change("draw", 5, 15, 88);
    change("hide", 0, 35, 55);
    change("hide", 1, 83, 65);
    open(1, 3100);
    change("tap", 3, 17, 17);
    change("tap", 5, 7, 74);
    change("tap", 6, 4, 77);
    change("show", 1, 2, 98);
    change("draw", 3, 41, 54);
    change("tap", 3, 22, 97);
    change("draw", 2, 23, 68);
    leave(1);
    change("show", 3, 115, 21);
    change("tap", 3, 6, 74);
    leave(0);

    probeEnd();
    return 0;
}
