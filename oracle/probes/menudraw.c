/*
 * MenuDrawMenu, as a program opens a menu of its own without the menu
 * key: its bar alone, the first time, no pull-down current; a title
 * tapped and an item chosen; drawn again, the pull-down it was left on
 * open; closed by a tap outside; and last drawn over, and again while it
 * shows. The active and draw windows after each.
 */

#include "probe.h"
#include "picture.h"

static MenuBarType *menu;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

/* Takes events until the pen is up and twenty nil events have come, each
 * to MenuHandleEvent with the probe's menu; a menu event recorded. */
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
        if (MenuHandleEvent(menu, &e, &error)) {
            number("menu handled, error", name, error);
            continue;
        }
    }
}

static void windows(const Char *name, FormType *form)
{
    WinHandle active = WinGetActiveWindow(), draw = WinGetDrawWindow();
    WinHandle own = FrmGetWindowHandle(form);

    probe("active window", name, active == own ? "the form's" : active == menu->barWin ? "the bar's" : "other");
    probe("draw window", name, draw == own ? "the form's" : draw == menu->barWin ? "the bar's" : "other");
    number("visible", name, menu->attr.visible);
    number("current menu", name, menu->curMenu);
    number("current item", name, menu->curItem);
    number("active menu", name, MenuGetActiveMenu() == menu);
}

static void tap(const Char *name, const Char *point)
{
    probeNote(name);
    probe("pen", point, "100");
    events(name);
    picture(name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;
    WinHandle was;
    RectangleType r;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1400);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    events("open");
    menu = MenuInit(1400);

    MenuDrawMenu(menu);
    picture("bar");
    windows("bar", form);
    tap("title", "stroke 50,8 50,8 after 100");
    windows("title", form);
    tap("item", "stroke 50,21 50,21 after 100");
    windows("item", form);

    MenuDrawMenu(menu);
    picture("again");
    windows("again", form);
    tap("outside", "stroke 80,120 80,120 after 100");
    windows("outside", form);

    menu->curMenu = noMenuSelection;
    MenuDrawMenu(menu);
    was = WinSetDrawWindow(WinGetDisplayWindow());
    RctSetRectangle(&r, 20, 0, 60, 40);
    WinDrawRectangle(&r, 0);
    WinSetDrawWindow(was);
    picture("drawn over");
    MenuDrawMenu(menu);
    picture("while it shows");
    windows("while it shows", form);
    probeEnd();
    return 0;
}
