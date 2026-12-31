/*
 * 6 pairs of forms, their size, frame, title and objects made in a
 * pseudo-random order, seed 5: the first drawn and given 7 changes, the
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
    change("draw", 3, 45, 114);
    change("hide", 5, 99, 59);
    change("tap", 1, 95, 99);
    change("label", 3, 4, 55);
    change("show", 1, 43, 65);
    change("title", 1, 18, 43);
    change("draw", 6, 11, 39);
    open(1, 2100);
    change("title", 0, 39, 22);
    change("show", 6, 92, 39);
    change("show", 4, 92, 6);
    change("tap", 1, 68, 51);
    change("show", 1, 94, 44);
    change("move", 3, 83, 53);
    change("hide", 2, 117, 4);
    leave(1);
    change("title", 0, 107, 26);
    change("tap", 6, 16, 80);
    leave(0);
    open(0, 2200);
    change("place", 5, 77, 159);
    change("tap", 4, 69, 7);
    change("show", 1, 112, 159);
    change("show", 5, 56, 46);
    change("tap", 5, 10, 120);
    change("show", 1, 13, 34);
    change("draw", 0, 46, 123);
    open(1, 2300);
    change("draw", 2, 4, 53);
    change("title", 2, 48, 9);
    change("show", 2, 91, 47);
    change("title", 1, 51, 35);
    change("tap", 1, 70, 47);
    change("draw", 1, 78, 38);
    change("label", 1, 69, 65);
    leave(1);
    change("tap", 2, 75, 90);
    change("place", 1, 104, 144);
    leave(0);
    open(0, 2400);
    change("draw", 2, 33, 9);
    change("hide", 0, 116, 27);
    change("draw", 5, 48, 3);
    change("place", 3, 123, 98);
    change("place", 3, 50, 75);
    change("hide", 3, 77, 0);
    change("place", 5, 73, 120);
    open(1, 2500);
    change("show", 3, 21, 30);
    change("draw", 6, 63, 21);
    change("show", 5, 54, 37);
    change("hide", 5, 8, 14);
    change("hide", 3, 8, 42);
    change("title", 0, 92, 27);
    change("tap", 4, 62, 3);
    leave(1);
    change("hide", 0, 56, 157);
    change("hide", 5, 34, 74);
    leave(0);
    open(0, 2600);
    change("hide", 2, 85, 157);
    change("title", 0, 98, 96);
    change("title", 1, 75, 110);
    change("hide", 5, 55, 46);
    change("hide", 4, 24, 9);
    change("show", 1, 51, 50);
    change("move", 1, 123, 89);
    open(1, 2700);
    change("place", 0, 60, 76);
    change("place", 4, 41, 119);
    change("hide", 3, 24, 39);
    change("show", 5, 9, 95);
    change("move", 3, 19, 141);
    change("hide", 2, 35, 41);
    change("tap", 2, 30, 8);
    leave(1);
    change("hide", 4, 88, 94);
    change("hide", 3, 5, 116);
    leave(0);
    open(0, 2800);
    change("draw", 3, 33, 3);
    change("tap", 2, 114, 57);
    change("hide", 4, 35, 79);
    change("hide", 3, 67, 103);
    change("show", 2, 33, 137);
    change("move", 0, 62, 21);
    change("tap", 3, 62, 70);
    open(1, 2900);
    change("move", 1, 31, 3);
    change("show", 6, 36, 23);
    change("hide", 1, 53, 49);
    change("place", 3, 71, 0);
    change("tap", 3, 16, 36);
    change("move", 1, 18, 44);
    change("hide", 6, 6, 44);
    leave(1);
    change("hide", 3, 27, 97);
    change("show", 4, 82, 16);
    leave(0);
    open(0, 3000);
    change("hide", 4, 24, 43);
    change("hide", 4, 72, 51);
    change("move", 3, 120, 136);
    change("hide", 5, 50, 96);
    change("hide", 6, 26, 131);
    change("tap", 5, 47, 99);
    change("title", 1, 6, 156);
    open(1, 3100);
    change("place", 4, 64, 60);
    change("tap", 4, 51, 57);
    change("tap", 4, 7, 68);
    change("place", 1, 46, 75);
    change("tap", 0, 26, 36);
    change("hide", 2, 3, 11);
    change("tap", 2, 52, 39);
    leave(1);
    change("label", 1, 60, 18);
    change("hide", 1, 76, 89);
    leave(0);

    probeEnd();
    return 0;
}
