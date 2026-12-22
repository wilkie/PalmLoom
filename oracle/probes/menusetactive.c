/*
 * MenuSetActiveMenu, as DicePro calls it with nil: on a form with a menu,
 * what it answers and the active menu after, nil set, a menu of the
 * probe's own made with MenuInit set, and nil again; after each, the menu
 * key handed to MenuHandleEvent with no menu given, the menu it opens
 * pictured, and told by the item chosen with the pen.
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

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;
    MenuBarType *formMenu, *own, *was;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1500);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    number("active menu", "before", MenuGetActiveMenu() != 0);
    menuKey("first");
    formMenu = MenuGetActiveMenu();
    number("active menu", "after the first", formMenu != 0);

    was = MenuSetActiveMenu(0);
    number("MenuSetActiveMenu nil", "answer", which(was, formMenu, 0));
    number("MenuSetActiveMenu nil", "active after",
        which(MenuGetActiveMenu(), formMenu, 0));
    menuKey("after nil");
    number("active menu", "after the key, after nil",
        which(MenuGetActiveMenu(), formMenu, 0));

    own = MenuInit(1510);
    was = MenuSetActiveMenu(own);
    number("MenuSetActiveMenu own", "answer", which(was, formMenu, own));
    number("MenuSetActiveMenu own", "active after",
        which(MenuGetActiveMenu(), formMenu, own));
    menuKey("after own");
    number("active menu", "after the key, after own",
        which(MenuGetActiveMenu(), formMenu, own));

    was = MenuSetActiveMenu(0);
    number("MenuSetActiveMenu nil again", "answer", which(was, formMenu, own));
    number("MenuSetActiveMenu nil again", "active after",
        which(MenuGetActiveMenu(), formMenu, own));
    MenuDispose(own);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
