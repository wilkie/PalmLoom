/*
 * What shows while a drag scrolls a field: a field of four lines given
 * ninety, the pen dragged from within it to below it and held till the
 * last lines show, pictured (picture.h), then back within it, pictured,
 * and lifted; the same to above it; and down again, lifted below. The
 * selection, the insertion point and the first line shown after each.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

static FormType *form;

#define LINES 90

static void fill(UInt16 id)
{
    MemHandle handle = MemHandleNew(LINES * 8 + 1);
    Char *p = MemHandleLock(handle);
    UInt16 i;

    for (i = 0; i < LINES; i++) {
        *p++ = '0' + i / 10;
        *p++ = '0' + i % 10;
        StrCopy(p, i % 3 ? " line\n" : " tall\n");
        p += 6;
    }
    *p = 0;
    MemHandleUnlock(handle);
    FldSetTextHandle(FrmGetObjectPtr(form, FrmGetObjectIndex(form, id)), handle);
}

/* A stroke, pictured where it stays: in one place it goes up and down. */
static void drag(const Char *name, const Char *points, UInt16 id, UInt16 one, UInt16 two)
{
    EventType event;
    FieldType *field;
    UInt32 until = TimGetTicks() + 460;
    UInt16 start, end;
    Char args[240], *p;

    StrCopy(args, name);
    StrCat(args, " 1");
    pictureLater(args, one);
    StrCopy(args, name);
    StrCat(args, " 2");
    pictureLater(args, two);
    StrCopy(args, "stroke ");
    StrCat(args, points);
    StrCat(args, " after 300");
    probe("pen", args, "3800");
    while (TimGetTicks() < until) {
        EvtGetEvent(&event, 5);
        if (!SysHandleEvent(&event))
            FrmHandleEvent(form, &event);
    }
    field = FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
    FldGetSelection(field, &start, &end);
    p = probeNumber(probeResult, start);
    *p++ = ' ';
    p = probeNumber(p, end);
    *p++ = ' ';
    p = probeNumber(p, FldGetInsPtPosition(field));
    *p++ = ' ';
    probeNumber(p, FldGetScrollPosition(field));
    probe("selected", name, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(3720);
    fill(3722);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    picture("drawn");

    drag("below", "20,45 30,95 30,100 30,95 30,100 30,95 30,100 30,95 30,100 30,95 30,100 30,95 30,100 30,95 40,62 40,67 40,62 40,67 40,62 40,67 40,62 40,67 40,62",
        3722, 2572, 3995);
    drag("above", "30,62 30,25 30,30 30,25 30,30 30,25 30,30 30,25 30,30 30,25 30,30 30,25 30,30 30,25 24,51 24,56 24,51 24,56 24,51 24,56 24,51 24,56 24,51",
        3722, 2536, 3968);
    drag("lifted below", "20,45 30,95 30,100 30,95 30,100 30,95 30,100 30,95 30,100 30,95 30,100 30,95 30,100 30,95 30,100 30,95 30,100 30,95 30,100 30,95",
        3722, 3257, 3930);
    picture("after");

    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
