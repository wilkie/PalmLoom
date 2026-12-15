/*
 * MenuInit, as a program keeps a menu of its own and hands it to
 * MenuHandleEvent itself: on a form without a menu, a menu made with
 * MenuInit, the active menu before and after; the menu key handled with
 * it, its menu opened and an item chosen with the pen; MenuDispose, and
 * the active menu after. Each screen by its hash.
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

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1400);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    number("active menu", "before", MenuGetActiveMenu() != 0);
    menu = MenuInit(1400);
    number("MenuInit", "made", menu != 0);
    number("active menu", "is it, after MenuInit", MenuGetActiveMenu() == menu);
    number("MenuInit", "menus", menu->numMenus);
    number("MenuInit", "current menu", menu->curMenu);
    number("MenuInit", "current item", menu->curItem);
    number("MenuInit", "visible", menu->attr.visible);
    EvtEnqueueKey(vchrMenu, 0, commandKeyMask);
    events("menu key");
    number("active menu", "is it, after the key", MenuGetActiveMenu() == menu);
    picture("opened");
    probe("pen", "tap 20 25 after 100", "100");
    events("tapped Undo");
    picture("chosen");
    MenuDispose(menu);
    number("active menu", "after MenuDispose", MenuGetActiveMenu() != 0);
    picture("disposed");
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
