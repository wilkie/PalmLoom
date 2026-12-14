/*
 * Text selected with the pen: `fields`'s form, its field of lines given
 * "The quick brown fox jumps over the lazy dog again", two lines of it,
 * and the pen dragged over it, strokes the host draws
 * (oracle/host/record.lua), each held at its ends: along its first line;
 * from there to the row below its text; back from its second line to its
 * first; a tap; from its first line to below the field; and from the row
 * below the text off its right. Every event is taken and dispatched as a
 * program does, the moves only counted, whether any came; after each, the
 * selection, the insertion point and the focus, and the screen by its
 * hash (picture.h).
 */

#include "probe.h"
#include "picture.h"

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

    return FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1302));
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

    probeNote(name);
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
    number("focus", name, FrmGetFocus(FrmGetActiveForm()));
}

static void tap(const Char *name, Int16 x, Int16 y)
{
    Char args[32], *p;
    UInt16 start, end;

    probeNote(name);
    StrCopy(args, "tap ");
    p = probeNumber(args + 4, x);
    *p++ = ' ';
    probeNumber(p, y);
    probe("pen", args, "200");
    events(name);
    picture(name);
    FldGetSelection(text(), &start, &end);
    number("selection start", name, start);
    number("selection end", name, end);
    number("insertion point", name, FldGetInsPtPosition(text()));
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    FrmGotoForm(1300);
    events("open");
    FrmSetFocus(FrmGetActiveForm(), FrmGetObjectIndex(FrmGetActiveForm(), 1302));
    FldInsert(text(), "The quick brown fox jumps over the lazy dog again", 49);
    FrmSetFocus(FrmGetActiveForm(), noFocus);
    picture("open");

    drag("along", "14,45 60,45", 800);
    drag("across", "60,45 40,67", 800);
    drag("back", "80,56 20,45", 800);
    tap("tap", 30, 45);
    drag("below", "20,45 50,100", 800);
    drag("off", "50,67 140,67", 800);

    probeEnd();
    return 0;
}
