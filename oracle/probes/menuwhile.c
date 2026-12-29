/*
 * The menu calls while a menu shows: the form's own menu opened with the
 * menu key, its pull-down with it, and then, each pictured (picture.h),
 *
 * * `again`: MenuDrawMenu of it, showing its pull-down;
 * * `set`: MenuSetActiveMenu of another, made with MenuInit; the menu key
 *   opening that; MenuDispose of the first, still showing; then of the
 *   other;
 * * `resource`: the form's menu made active again and opened, and
 *   MenuSetActiveMenuRscID of the other; the menu key; MenuDispose of the
 *   first, and of the one then active.
 *
 * After each, which menu is active, which window is, and which is drawn in.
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

/* The menu key, with what follows it, and then the screen pictured. */
static void menuKey(const Char *name)
{
    EvtEnqueueKey(vchrMenu, 0, commandKeyMask);
    events(name);
}

/* Which menu a pointer is: 0 nil, 1 the form's, 2 the probe's own, 3
 * another. */
static Int32 which(MenuBarType *menu, MenuBarType *form, MenuBarType *own)
{
    if (menu == 0)
        return 0;
    if (menu == form)
        return 1;
    if (menu == own)
        return 2;
    return 3;
}

static FormType *form;
static MenuBarType *formMenu, *own;

/* Which window one is: 0 nil, 1 the form's, 2 the display, 3 another. */
static Int32 window(WinHandle w)
{
    if (w == 0)
        return 0;
    if (w == FrmGetWindowHandle(form))
        return 1;
    if (w == WinGetDisplayWindow())
        return 2;
    return 3;
}

static void state(const Char *name)
{
    number("active menu", name, which(MenuGetActiveMenu(), formMenu, own));
    number("active window", name, window(WinGetActiveWindow()));
    number("draw window", name, window(WinGetDrawWindow()));
    picture(name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    MenuBarType *was;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1500);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    menuKey("open");
    formMenu = MenuGetActiveMenu();
    state("open");

    probeNote("again");
    MenuDrawMenu(formMenu);
    state("drawn again");
    events("drawn again");
    state("drawn again, after");

    probeNote("set");
    own = MenuInit(1510);
    was = MenuSetActiveMenu(own);
    number("MenuSetActiveMenu", "showing", which(was, formMenu, own));
    state("set");
    menuKey("set, the key");
    state("set, the key");
    MenuDispose(formMenu);
    state("the first disposed of");
    MenuDispose(own);
    state("the other disposed of");
    MenuSetActiveMenu(0);
    events("disposed of");
    state("disposed of, after");

    probeNote("resource");
    formMenu = MenuInit(1500);
    own = 0;
    MenuSetActiveMenu(formMenu);
    menuKey("open again");
    state("open again");
    MenuSetActiveMenuRscID(1510);
    state("resource");
    menuKey("resource, the key");
    state("resource, the key");
    own = MenuGetActiveMenu();
    MenuDispose(formMenu);
    state("resource, the first disposed of");
    MenuDispose(own);
    state("resource, the other disposed of");

    MenuSetActiveMenu(0);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
