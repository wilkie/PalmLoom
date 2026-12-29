/*
 * A form of twelve objects given 50 calls in a pseudo-random order, seed
 * 10: objects hidden, shown, moved, given other bounds and the focus,
 * the title and labels changed, the scroll bar set, the form erased and
 * drawn; each call, and after it the focus, the object's place and bounds;
 * and the screen by hash (picture.h).
 */

#include "probe.h"
#include "picture.h"

#define FIRST 4071
#define OBJECTS 11

static UInt32 seed = 10UL;

static UInt16 any(UInt16 below)
{
    seed = seed * 1103515245UL + 12345;
    return (UInt16)((seed >> 16) % below);
}

static Char *next(Char *p, Int32 value)
{
    p = probeNumber(p, value);
    *p++ = ' ';
    *p = 0;
    return p;
}

UInt32 PilotMain(UInt16 cmd, void *params, UInt16 flags)
{
    static Char args[60];
    static Char titles[4][20] = { "New title", "T", "A much longer one", "" };
    FormType *form;
    UInt16 step;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(4070);
    FrmSetActiveForm(form);
    FldInsert(FrmGetObjectPtr(form, FrmGetObjectIndex(form, 4073)), "Some words", 10);
    FrmDrawForm(form);
    picture("drawn");
    for (step = 0; step < 50; step++) {
        UInt16 which = any(OBJECTS), value = any(8), call = any(19);
        UInt16 index = FrmGetObjectIndex(form, FIRST + which);
        Int16 x = any(120), y = 18 + any(110), scroll, least, most, page;
        const Char *name;
        RectangleType r;
        Coord atX, atY;
        Char *p = args;

        p = next(p, step);
        p = next(p, which);
        p = next(p, value);
        p = next(p, x);
        next(p, y);
        switch (call) {
        case 0:
        case 1:
            name = "FrmHideObject";
            FrmHideObject(form, index);
            break;
        case 2:
        case 3:
        case 4:
            name = "FrmShowObject";
            FrmShowObject(form, index);
            break;
        case 5:
        case 6:
            name = "FrmSetObjectPosition";
            FrmSetObjectPosition(form, index, x, y);
            break;
        case 7:
            name = "FrmSetObjectBounds";
            FrmGetObjectBounds(form, index, &r);
            r.topLeft.x = x;
            r.topLeft.y = y;
            FrmSetObjectBounds(form, index, &r);
            break;
        case 8:
            name = "FrmSetTitle";
            FrmSetTitle(form, titles[value & 3]);
            break;
        case 9:
            name = "FrmCopyTitle";
            FrmCopyTitle(form, titles[value & 1]);
            break;
        case 10:
            name = "FrmCopyLabel";
            FrmCopyLabel(form, value & 1 ? 4071 : 4072, value & 2 ? "New" : value & 4 ? "Words" : "");
            break;
        case 11:
        case 12:
            name = "FrmSetFocus";
            index = FrmGetObjectIndex(form, 4073 + (value & 1));
            FrmSetFocus(form, value > 5 ? noFocus : index);
            break;
        case 13:
        case 14:
            name = "SclSetScrollBar";
            SclSetScrollBar(FrmGetObjectPtr(form, FrmGetObjectIndex(form, 4079)), value, 0, 7 + (value & 3), 1 + (x & 7));
            break;
        case 15:
            name = "FrmEraseForm";
            FrmEraseForm(form);
            break;
        case 16:
            name = "FldInsert";
            FldInsert(FrmGetObjectPtr(form, FrmGetObjectIndex(form, 4073 + (value & 1))), "a b", 1 + value % 3);
            break;
        default:
            name = "FrmDrawForm";
            FrmDrawForm(form);
        }
        FrmGetObjectPosition(form, index, &atX, &atY);
        p = next(probeResult, (Int16)FrmGetFocus(form));
        p = next(p, atX);
        p = next(p, atY);
        FrmGetObjectBounds(form, index, &r);
        p = next(p, r.topLeft.x);
        p = next(p, r.topLeft.y);
        p = next(p, r.extent.x);
        p = next(p, r.extent.y);
        SclGetScrollBar(FrmGetObjectPtr(form, FrmGetObjectIndex(form, 4079)), &scroll, &least, &most, &page);
        p = next(p, scroll);
        p = next(p, most);
        p = next(p, page);
        *p++ = InsPtEnabled() ? 'I' : '-';
        *p++ = ' ';
        *p = 0;
        StrCat(probeResult, FrmGetTitle(form) ? FrmGetTitle(form) : "none");
        probe(name, args, probeResult);
        picture(args);
    }
    probeEnd();
    return 0;
}
