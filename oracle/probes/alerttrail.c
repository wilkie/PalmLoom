/*
 * An alert's height by how its message ends, as BattleShip's ends with a
 * newline: the same line with no newline after it, with one and with two;
 * ten lines and a newline, as BattleShip's fills the screen; and fourteen
 * lines, more than the screen holds. Each pictured, its OK tapped. The
 * alerts are in alerttrail.rcp.
 */

#include "probe.h"
#define PICTURE_LATER
#include "picture.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void events(void)
{
    EventType e;
    Int16 quiet = 0, i, x, y;
    Boolean down;

    for (i = 0; i < 400 && quiet < 20; i++) {
        EvtGetEvent(&e, 2);
        EvtGetPen(&x, &y, &down);
        if (e.eType == nilEvent) {
            if (!down)
                quiet++;
            continue;
        }
        quiet = 0;
        if (!SysHandleEvent(&e))
            FrmDispatchEvent(&e);
    }
}

static void alert(const Char *name, UInt16 id)
{
    probeNote(name);
    pictureLater(name, 500);
    probe("pen", "tap 12 148 after 1000", "200");
    number("answer", name, FrmAlert(id));
    events();
}

static Boolean handler(EventType *e)
{
    return false;
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1800);
    FrmSetActiveForm(form);
    FrmSetEventHandler(form, handler);
    FrmDrawForm(form);
    alert("plain", 1801);
    alert("newline", 1802);
    alert("two", 1803);
    alert("ten", 1805);
    alert("tall", 1804);
    picture("after");
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
