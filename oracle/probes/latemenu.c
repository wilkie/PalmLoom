/*
 * Calls new in 3.0 on forms.
 *
 * * MenuSetActiveMenuRscID: another menu's id, one of no menu, and the
 *   form's; whether a menu is active after, and the one the menu key opens,
 *   pictured and told by the item chosen with the pen.
 * * FrmPointInTitle: about the edges of a form's title and a dialog's.
 * * WinSetWindowBounds: a form's window moved before it is drawn, its
 *   bounds and its clip after, and the form drawn.
 *
 * The forms are in latemenu.rcp.
 */

#include "probe.h"
#include "picture.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

/* Events until the pen is up and twenty nil events have come, each to
 * MenuHandleEvent with no menu; a menu event recorded. */
static void events(const Char *name)
{
    EventType e;
    Int16 quiet = 0, i, x, y;
    Boolean down;
    UInt16 error;

    for (i = 0; i < 400 && quiet < 20; i++) {
        EvtGetEvent(&e, 2);
        EvtGetPen(&x, &y, &down);
        if (e.eType == nilEvent) {
            if (!down)
                quiet++;
            continue;
        }
        quiet = 0;
        if (e.eType == menuEvent) {
            number("menu event", name, e.data.menu.itemID);
            continue;
        }
        if (SysHandleEvent(&e))
            continue;
        error = 0x5555;
        if (MenuHandleEvent(0, &e, &error))
            continue;
    }
}

/* The menu key, the screen pictured with what it opened, then the first
 * item's place tapped. */
static void menuKey(const Char *name)
{
    EvtEnqueueKey(vchrMenu, 0, commandKeyMask);
    events(name);
    picture(name);
    probe("pen", "tap 20 18 after 100", "100");
    events(name);
}

static void menu(const Char *name, UInt16 id)
{
    probeNote(name);
    MenuSetActiveMenuRscID(id);
    number("active menu", name, MenuGetActiveMenu() != 0);
    menuKey(name);
}

static void points(const Char *name, FormType *form)
{
    static const Int16 xs[] = { -1, 0, 1, 30, 40, 50, 155, 156 };
    static const Int16 ys[] = { -1, 0, 1, 11, 12, 13, 14, 15 };
    Char args[30], *p;
    Int16 i, j;

    for (i = 0; i < 8; i++) {
        StrCopy(args, name);
        p = args + StrLen(args);
        *p++ = ' ';
        probeNumber(p, ys[i]);
        for (j = 0; j < 8; j++)
            probeResult[j] = FrmPointInTitle(form, xs[j], ys[i]) ? '1' : '0';
        probeResult[8] = 0;
        probe("FrmPointInTitle", args, probeResult);
    }
}

static void rectangle(const Char *function, const Char *args, const RectangleType *r)
{
    Char *p = probeNumber(probeResult, r->topLeft.x);

    *p++ = ' ';
    p = probeNumber(p, r->topLeft.y);
    *p++ = ' ';
    p = probeNumber(p, r->extent.x);
    *p++ = ' ';
    probeNumber(p, r->extent.y);
    probe(function, args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form, *dialog, *moved;
    RectangleType r;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(2100);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    menu("before any", 2110);
    menu("the form's", 2100);
    menu("the other", 2110);
    menu("of none", 0);

    probeNote("points");
    points("form", form);
    dialog = FrmInitForm(2120);
    FrmSetActiveForm(dialog);
    points("dialog", dialog);
    FrmDrawForm(dialog);
    points("dialog drawn", dialog);
    FrmEraseForm(dialog);
    FrmDeleteForm(dialog);

    probeNote("moved");
    moved = FrmInitForm(2130);
    RctSetRectangle(&r, 20, 30, 100, 60);
    WinSetWindowBounds(FrmGetWindowHandle(moved), &r);
    FrmSetActiveForm(moved);
    WinGetWindowBounds(&r);
    rectangle("bounds", "moved", &r);
    WinGetClip(&r);
    rectangle("clip", "moved", &r);
    FrmDrawForm(moved);
    picture("moved");
    FrmDeleteForm(moved);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
