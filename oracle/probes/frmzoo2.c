/*
 * 6 pairs of forms, their size, frame, title and objects made in a
 * pseudo-random order, seed 2: the first drawn and given 7 changes, the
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
    change("title", 2, 2, 48);
    change("hide", 1, 12, 69);
    change("show", 5, 27, 133);
    change("hide", 2, 62, 53);
    change("place", 1, 8, 14);
    change("title", 2, 44, 63);
    change("hide", 1, 29, 17);
    open(1, 2100);
    change("hide", 0, 2, 95);
    change("show", 2, 20, 47);
    change("tap", 4, 0, 98);
    change("hide", 4, 31, 38);
    change("hide", 0, 44, 28);
    change("draw", 2, 62, 7);
    change("move", 2, 70, 11);
    leave(1);
    change("place", 3, 39, 121);
    change("hide", 2, 80, 26);
    leave(0);
    open(0, 2200);
    change("label", 1, 50, 4);
    change("hide", 4, 105, 124);
    change("show", 4, 18, 1);
    change("hide", 3, 95, 78);
    change("hide", 6, 56, 125);
    change("hide", 2, 95, 100);
    change("move", 6, 35, 88);
    open(1, 2300);
    change("hide", 4, 16, 15);
    change("hide", 1, 39, 42);
    change("place", 6, 13, 88);
    change("hide", 1, 39, 84);
    change("hide", 4, 46, 90);
    change("hide", 4, 22, 58);
    change("title", 2, 17, 61);
    leave(1);
    change("tap", 4, 107, 125);
    change("hide", 6, 101, 59);
    leave(0);
    open(0, 2400);
    change("hide", 1, 51, 55);
    change("tap", 6, 77, 98);
    change("hide", 2, 49, 142);
    change("label", 2, 75, 148);
    change("move", 2, 78, 35);
    change("tap", 1, 55, 123);
    change("draw", 3, 72, 44);
    open(1, 2500);
    change("tap", 4, 26, 18);
    change("hide", 3, 62, 16);
    change("move", 5, 86, 85);
    change("hide", 4, 64, 117);
    change("hide", 1, 78, 88);
    change("place", 2, 32, 34);
    change("show", 1, 63, 97);
    leave(1);
    change("tap", 4, 37, 39);
    change("label", 1, 71, 119);
    leave(0);
    open(0, 2600);
    change("place", 5, 74, 136);
    change("tap", 4, 18, 94);
    change("place", 2, 123, 44);
    change("draw", 2, 112, 122);
    change("show", 0, 80, 97);
    change("hide", 1, 26, 89);
    change("draw", 1, 19, 111);
    open(1, 2700);
    change("draw", 1, 41, 60);
    change("place", 5, 69, 72);
    change("tap", 4, 115, 38);
    change("title", 0, 25, 127);
    change("show", 2, 42, 64);
    change("place", 2, 46, 64);
    change("title", 2, 24, 63);
    leave(1);
    change("tap", 1, 11, 86);
    change("tap", 2, 15, 36);
    leave(0);
    open(0, 2800);
    change("tap", 2, 97, 86);
    change("tap", 5, 100, 134);
    change("tap", 5, 41, 130);
    change("show", 1, 53, 44);
    change("show", 4, 76, 87);
    change("show", 4, 109, 33);
    change("title", 2, 76, 25);
    open(1, 2900);
    change("move", 1, 34, 18);
    change("move", 5, 35, 14);
    change("tap", 4, 17, 35);
    change("hide", 6, 3, 38);
    change("show", 5, 27, 12);
    change("tap", 4, 5, 8);
    change("hide", 6, 95, 16);
    leave(1);
    change("tap", 6, 121, 138);
    change("tap", 1, 57, 36);
    leave(0);
    open(0, 3000);
    change("tap", 5, 33, 54);
    change("show", 2, 96, 16);
    change("tap", 6, 114, 71);
    change("hide", 6, 126, 122);
    change("show", 2, 76, 58);
    change("tap", 2, 85, 151);
    change("tap", 5, 100, 134);
    open(1, 3100);
    change("show", 3, 82, 27);
    change("hide", 4, 33, 85);
    change("show", 1, 79, 93);
    change("place", 3, 15, 58);
    change("place", 3, 60, 48);
    change("show", 2, 30, 28);
    change("draw", 0, 67, 11);
    leave(1);
    change("draw", 5, 0, 13);
    change("tap", 4, 110, 102);
    leave(0);

    probeEnd();
    return 0;
}
