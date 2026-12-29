/*
 * What shows while the pen is held: text dragged over in a field of three
 * lines, along its line and on, back past where it went down, down two
 * lines, and off its right; in a field of one line, off it below; and a
 * form's title's "i", held, off it and back on, lifted off it. Pictured
 * (picture.h) with the pen down and after it is lifted, and the selection
 * and insertion point then.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

static FormType *form;

static void fill(UInt16 id, const Char *text)
{
    MemHandle handle = MemHandleNew(StrLen(text) + 1);

    StrCopy(MemHandleLock(handle), text);
    MemHandleUnlock(handle);
    FldSetTextHandle(FrmGetObjectPtr(form, FrmGetObjectIndex(form, id)), handle);
}

/* A stroke, pictured where it stays: in one place it goes up and down. */
static void drag(const Char *name, const Char *points, UInt16 id, UInt16 one, UInt16 two, UInt16 three)
{
    EventType event;
    FieldType *field;
    UInt32 until = TimGetTicks() + 260;
    UInt16 start, end;
    Char args[240], *p;

    StrCopy(args, name);
    StrCat(args, " 1");
    pictureLater(args, one);
    StrCopy(args, name);
    StrCat(args, " 2");
    pictureLater(args, two);
    if (three) {
        StrCopy(args, name);
        StrCat(args, " 3");
        pictureLater(args, three);
    }
    StrCopy(args, "stroke ");
    StrCat(args, points);
    StrCat(args, " after 300");
    probe("pen", args, "1800");
    while (TimGetTicks() < until) {
        EvtGetEvent(&event, 5);
        if (!SysHandleEvent(&event))
            FrmHandleEvent(form, &event);
    }
    if (!id)
        return;
    field = FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
    FldGetSelection(field, &start, &end);
    p = probeNumber(probeResult, start);
    *p++ = ' ';
    p = probeNumber(p, end);
    *p++ = ' ';
    probeNumber(p, FldGetInsPtPosition(field));
    probe("selected", name, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(3700);
    fill(3702, "Several words on the first\nand more words on a second\nand a third of them");
    fill(3703, "One line of words");
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    picture("drawn");

    drag("along", "30,62 50,62 50,66 50,62 50,66 50,62 50,66 50,62 90,62 90,66 90,62 90,66 90,62 90,66 90,62",
        3702, 933, 2000, 0);
    drag("back", "60,62 90,62 90,66 90,62 90,66 90,62 90,66 90,62 30,62 30,66 30,62 30,66 30,62 30,66 30,62",
        3702, 948, 2043, 0);
    drag("down", "40,62 60,73 60,77 60,73 60,77 60,73 60,77 60,73 70,84 70,88 70,84 70,88 70,84 70,88 70,84",
        3702, 1132, 1948, 0);
    drag("right", "40,73 90,73 90,77 90,73 90,77 90,73 90,77 90,73 155,73 155,77 155,73 155,77 155,73 155,77 155,73",
        3702, 1085, 2067, 0);
    drag("one line", "20,122 40,122 40,126 40,122 40,126 40,122 40,126 40,122 50,145 50,149 50,145 50,149 50,145 50,149 50,145",
        3703, 1019, 1968, 0);
    drag("i", "150,43 150,47 150,43 150,47 150,43 150,47 150,43 140,60 140,64 140,60 140,64 140,60 140,64 140,60 150,43 150,47 150,43 150,47 150,43 150,47 150,43 140,60",
        0, 565, 1165, 1765);
    picture("after");

    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
