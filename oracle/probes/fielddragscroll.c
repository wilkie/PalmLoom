/*
 * A field scrolled by the pen dragged out of it: a field of four lines
 * given ninety, a number and a few letters each, and the pen dragged from
 * within it to below it, held there; again, from the lines then shown;
 * to above it; below it and back within; and below it by its last lines,
 * no more to show. As fieldselect: each event but the moves, and after
 * each drag the field's scroll position, the selection, the insertion
 * point and the screen by its hash (picture.h).
 */

#include "probe.h"
#include "picture.h"

#define LINES 90

static Boolean handler(EventType *e)
{
    return false;
}

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static FieldType *text(void)
{
    FormType *form = FrmGetActiveForm();

    return FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1312));
}

static void events(const Char *name)
{
    EventType e;
    Char args[48], *p;
    Int16 n = 0, quiet = 0, i, moves = 0;
    Int16 x, y;
    Boolean down;

    for (i = 0; i < 600 && quiet < 20; i++) {
        EvtGetEvent(&e, 2);
        EvtGetPen(&x, &y, &down);
        if (e.eType == nilEvent) {
            if (!down)
                quiet++;
            continue;
        }
        quiet = 0;
        if (e.eType == penMoveEvent) {
            moves++;
            FrmDispatchEvent(&e);
            continue;
        }
        StrCopy(args, name);
        p = args + StrLen(args);
        *p++ = ' ';
        probeNumber(p, n++);
        p = probeNumber(probeResult, e.eType);
        *p++ = ' ';
        p = probeNumber(p, e.screenX);
        *p++ = ' ';
        probeNumber(p, e.screenY);
        probe("event", args, probeResult);
        if (e.eType == frmLoadEvent) {
            FormType *form = FrmInitForm(e.data.frmLoad.formID);
            FrmSetActiveForm(form);
            FrmSetEventHandler(form, handler);
        } else if (e.eType == frmOpenEvent) {
            FrmDrawForm(FrmGetActiveForm());
        } else {
            number("dispatched", args, FrmDispatchEvent(&e));
        }
    }
    number("moves", name, moves > 0);
}

static void drag(const Char *name, const Char *points, Int16 ms)
{
    Char args[64];
    UInt16 start, end;
    UInt32 at;

    probeNote(name);
    // Asked for as a tick turns, a hundred apart, so that the pen meets the
    // host's frames the same way wherever the events before it ended.
    for (at = (TimGetTicks() / 100 + 1) * 100; TimGetTicks() < at;)
        ;
    StrCopy(args, "stroke ");
    StrCat(args, points);
    StrCat(args, " after 100");
    probeNumber(probeResult, ms);
    probe("pen", args, probeResult);
    events(name);
    picture(name);
    FldGetSelection(text(), &start, &end);
    number("selection start", name, start);
    number("selection end", name, end);
    number("insertion point", name, FldGetInsPtPosition(text()));
    number("scroll position", name, FldGetScrollPosition(text()));
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    MemHandle lines;
    Char *p;
    Int16 i, j;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    FrmGotoForm(1310);
    events("open");
    lines = MemHandleNew(LINES * 8 + 1);
    p = MemHandleLock(lines);
    for (i = 0; i < LINES; i++) {
        p[0] = '0' + i / 10;
        p[1] = '0' + i % 10;
        for (j = 2; j < 7; j++)
            p[j] = 'a' + (i + j) % 26;
        p[7] = '\n';
        p += 8;
    }
    *p = 0;
    MemHandleUnlock(lines);
    FldSetTextHandle(text(), lines);
    FldDrawField(text());
    picture("open");

    drag("below", "20,45 40,100", 800);
    drag("below again", "30,56 20,100", 400);
    drag("above", "30,67 20,20", 400);
    drag("and back", "20,56 30,100 30,60", 1000);
    FldSetScrollPosition(text(), 84 * 8);
    drag("to the last", "20,45 30,100", 800);

    probeEnd();
    return 0;
}
