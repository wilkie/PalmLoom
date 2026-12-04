/*
 * Menus: a form's menu, by command keys and by the pen. Each event that
 * comes, and what MenuHandleEvent and the form make of it; each screen by
 * its hash (picture.h). The form and its menu are in menus.rcp.
 *
 * * `open`: the form, and its menu before anything is asked of it.
 * * `command`: command keys, a shortcut's letter in either case, and one
 *   that is no item's.
 * * `menu key`: the menu opened by its key, and the pen put down away
 *   from it.
 * * `loaded`: a command key once the menu is loaded; items chosen with
 *   the pen, and a second menu opened from the bar.
 * * `title`: the pen on the title.
 */

#define ALLOW_ACCESS_TO_INTERNALS_OF_WINDOWS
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

static void named(Char *out, const Char *what, Int32 n)
{
    StrCopy(out, what);
    out += StrLen(out);
    *out++ = ' ';
    probeNumber(out, n);
}

static Char *field(Char *p, Int32 value)
{
    *p++ = ' ';
    return probeNumber(p, value);
}

/* An object's pointer, by name: the form's object of that id, or other. */
static Char *pointer(Char *p, UInt16 id, const void *object)
{
    FormType *form = FrmGetActiveForm();
    const void *ours = form ? FrmGetObjectPtr(form, FrmGetObjectIndex(form, id)) : 0;

    StrCopy(p, object == ours ? " its object" : " other");
    return p + StrLen(p);
}

/* A window by name: the active form's, nil, or other. */
/* A window by name: nil, the active form's, the active menu's bar or one
 * of its pull-downs, as its structure says, or other. */
static Char *window(Char *p, WinHandle w)
{
    FormType *form = FrmGetActiveForm();
    MenuBarType *menu = MenuGetActiveMenu();
    Int16 i;

    if (!w) {
        StrCopy(p, " nil");
    } else if (form && w == FrmGetWindowHandle(form)) {
        StrCopy(p, " the form's");
    } else if (menu && w == menu->barWin) {
        StrCopy(p, " the bar");
    } else {
        StrCopy(p, " other");
        for (i = 0; menu && i < menu->numMenus; i++) {
            if (w == menu->menus[i].menuWin) {
                StrCopy(p, " pull-down ");
                probeNumber(p + 11, i);
            }
        }
    }
    return p + StrLen(p);
}

/* An event as what its type says of it: its type, whether the pen is down
 * and where, and its data's fields, pointers by name. The bytes it does
 * not say are left as they were on the system's stack, which differs
 * between the ROMs, and are not recorded. */
static void describe(const EventType *e)
{
    Char *p = probeNumber(probeResult, e->eType);

    /* A menu's event is its type and its item: the rest is as the
     * system's stack left it, which differs between the ROMs. */
    if (e->eType == menuEvent) {
        field(p, e->data.menu.itemID);
        return;
    }
    p = field(p, e->penDown);
    p = field(p, e->screenX);
    p = field(p, e->screenY);
    switch (e->eType) {
    case penDownEvent:
        p = field(p, e->tapCount);
        break;
    case penUpEvent:
        p = field(p, e->data.penUp.start.x);
        p = field(p, e->data.penUp.start.y);
        p = field(p, e->data.penUp.end.x);
        p = field(p, e->data.penUp.end.y);
        break;
    case ctlEnterEvent:
    case ctlExitEvent:
        p = field(p, e->tapCount);
        p = field(p, e->data.ctlEnter.controlID);
        p = pointer(p, e->data.ctlEnter.controlID, e->data.ctlEnter.pControl);
        break;
    case ctlSelectEvent:
        p = field(p, e->data.ctlSelect.controlID);
        p = pointer(p, e->data.ctlSelect.controlID, e->data.ctlSelect.pControl);
        p = field(p, e->data.ctlSelect.on);
        break;
    case ctlRepeatEvent:
        p = field(p, e->data.ctlRepeat.controlID);
        p = pointer(p, e->data.ctlRepeat.controlID, e->data.ctlRepeat.pControl);
        break;
    case lstEnterEvent:
        p = field(p, e->tapCount);
        p = field(p, e->data.lstEnter.listID);
        p = pointer(p, e->data.lstEnter.listID, e->data.lstEnter.pList);
        break;
    case lstSelectEvent:
        p = field(p, e->data.lstSelect.listID);
        p = pointer(p, e->data.lstSelect.listID, e->data.lstSelect.pList);
        p = field(p, e->data.lstSelect.selection);
        break;
    case frmLoadEvent:
    case frmOpenEvent:
    case frmTitleEnterEvent:
    case frmTitleSelectEvent:
        p = field(p, e->tapCount);
        p = field(p, e->data.frmLoad.formID);
        break;
    case keyDownEvent:
        p = field(p, e->data.keyDown.chr);
        p = field(p, e->data.keyDown.keyCode);
        p = field(p, e->data.keyDown.modifiers);
        break;
    case fldEnterEvent:
    case fldChangedEvent:
        p = field(p, e->data.fldEnter.fieldID);
        p = pointer(p, e->data.fldEnter.fieldID, e->data.fldEnter.pField);
        break;
    case menuEvent:
        p = field(p, e->data.menu.itemID);
        break;
    case winEnterEvent:
    case winExitEvent:
        p = window(p, e->data.winEnter.enterWindow);
        p = window(p, e->data.winEnter.exitWindow);
        break;
    default:
        *p++ = ' ';
        probeHex(p, (const UInt8 *)&e->data, 16);
    }
}

static FormType *form;

/* Takes events until the pen is up and twenty nil events have come:
 * each to MenuHandleEvent, and to the form where that leaves it. */
static void events(const Char *name)
{
    EventType e;
    Char args[48];
    Int16 n = 0, quiet = 0, i, x, y;
    Boolean down;
    UInt16 error;

    for (i = 0; i < 400 && quiet < 20; i++) {
        MemSet(&e, sizeof e, 0xAA);
        EvtGetEvent(&e, 2);
        EvtGetPen(&x, &y, &down);
        if (e.eType == nilEvent) {
            if (!down)
                quiet++;
            continue;
        }
        quiet = 0;
        named(args, name, n++);
        describe(&e);
        probe("event", args, probeResult);
        if (e.eType == frmLoadEvent) {
            form = FrmInitForm(e.data.frmLoad.formID);
            FrmSetActiveForm(form);
            FrmSetEventHandler(form, handler);
            continue;
        }
        if (e.eType == frmOpenEvent) {
            FrmDrawForm(FrmGetActiveForm());
            continue;
        }
        error = 0x5555;
        if (MenuHandleEvent(0, &e, &error)) {
            number("menu handled, error", args, error);
            continue;
        }
        number("dispatched", args, FrmDispatchEvent(&e));
    }
}

static void menuState(const Char *name)
{
    Char *p;

    p = probeNumber(probeResult, MenuGetActiveMenu() != 0);
    p = field(p, InsPtEnabled());
    p = window(p, WinGetActiveWindow());
    p = window(p, WinGetDrawWindow());
    if (MenuGetActiveMenu()) {
        MenuBarType *menu = MenuGetActiveMenu();

        p = field(p, menu->curMenu);
        p = field(p, menu->curItem);
        p = field(p, menu->attr.visible);
        p = field(p, menu->attr.commandPending);
    }
    probe("menu active, insertion point, active window, draw window, menu, item, visible, pending", name, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    probeNote("open");
    menuState("before");
    FrmGotoForm(1400);
    events("open");
    menuState("open");
    picture("open");

    probeNote("command");
    EvtEnqueueKey('x', 0, commandKeyMask);
    events("x");
    EvtEnqueueKey('S', 0, commandKeyMask);
    events("S");
    EvtEnqueueKey('q', 0, commandKeyMask);
    events("q");
    menuState("command");
    picture("command");

    probeNote("menu key");
    EvtEnqueueKey(vchrMenu, 0, commandKeyMask);
    events("menu key");
    menuState("menu key");
    picture("menu key");
    probe("pen", "tap 80 150", "200");
    events("away");
    menuState("away");
    picture("away");

    probeNote("loaded");
    EvtEnqueueKey('x', 0, commandKeyMask);
    events("x again");
    EvtEnqueueKey(vchrCommand, 0, commandKeyMask);
    events("command stroke");
    menuState("command stroke");
    picture("command stroke");
    EvtEnqueueKey('x', 0, 0);
    events("x after it");
    menuState("x after it");
    picture("x after it");
    EvtEnqueueKey(vchrCommand, 0, commandKeyMask);
    EvtEnqueueKey('q', 0, 0);
    events("q after it");
    menuState("q after it");
    picture("q after it");
    EvtEnqueueKey(vchrMenu, 0, commandKeyMask);
    events("open for Cut");
    probe("pen", "tap 20 30", "200");
    events("Cut");
    menuState("Cut");
    picture("Cut");
    EvtEnqueueKey(vchrMenu, 0, commandKeyMask);
    events("open for Options");
    probe("pen", "tap 40 6", "200");
    events("Options");
    menuState("Options");
    picture("Options");
    probe("pen", "tap 50 20", "200");
    events("About");
    menuState("About");
    picture("About");

    probeNote("title");
    probe("pen", "tap 10 5", "200");
    events("title");
    menuState("title");
    picture("title");
    probe("pen", "tap 80 150", "200");
    events("closed");
    picture("closed");

    probeEnd();
    return 0;
}
