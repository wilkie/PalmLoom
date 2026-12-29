/*
 * 60 menu calls in a pseudo-random order, seed 2UL, on two menu bars
 * and the form's own: bars made, set active, drawn, and disposed of, the
 * command mode's line erased, and events given to them, the menu key and
 * the command stroke, letters with the command key and without, taps on
 * the bar, on its menus and off them. After each what it answers, the
 * error, the `menuEvent` sent, which bar is active, its flags, open menu
 * and item, whether the insertion point is on, what of the
 * dynamic heap is in use but the menus' saved bits; and the screen by hash (picture.h).
 */

#include "probe.h"
#include "picture.h"

static UInt32 seed = 2UL;

static UInt16 any(UInt16 below)
{
    seed = seed * 1103515245UL + 12345;
    return (UInt16)((seed >> 16) % below);
}

static Char *next(Char *p, Int32 value)
{
    p = probeNumber(p, value);
    *p++ = ' ';
    *p = 0;
    return p;
}

MemPtr MemHeapPtr(UInt16 heapID) SYS_TRAP(sysTrapMemHeapPtr);

/* A chunk's size, less what it has to spare. */
static Int32 chunk(const UInt8 *at)
{
    return (*(UInt32 *)at & 0xFFFFFFL) - (*at & 15);
}

/* The dynamic heap's chunks in use, together. */
static Int32 used(void)
{
    UInt8 *heap = MemHeapPtr(0), *at = heap + 12 + 4L * *(UInt16 *)(heap + 6);
    Int32 sum = 0;

    for (; *(UInt32 *)at & 0xFFFFFFL; at += *(UInt32 *)at & 0xFFFFFFL)
        if (!(*at & 0x80))
            sum += chunk(at);
    return sum;
}

/*
 * The bits a saved window's chunk takes: compressed, a length that
 * depends on what the stack held past an odd width, so not counted.
 */
static Int32 bits(UInt32 window)
{
    return window ? chunk(**(UInt8 ***)(window + 26) - 8) : 0;
}

static Int32 kept(MenuBarType *bar)
{
    UInt32 *at = (UInt32 *)bar;
    Int32 sum;
    UInt16 menu;

    if (!bar)
        return 0;
    sum = bits(at[3]);
    if (at[0])
        sum += bits(at[1]);
    for (menu = 0; menu < bar->numMenus; menu++)
        if (bar->menus[menu].menuWin)
            sum += bits((UInt32)bar->menus[menu].bitsBehind);
    return sum;
}

static void tap(Int16 x, Int16 y)
{
    Char text[40];
    Char *p = text + 4;

    StrCopy(text, "tap ");
    p = next(p, x);
    p = next(p, y);
    StrCopy(p, "after 5");
    probe("pen", text, "50");
}

UInt32 PilotMain(UInt16 cmd, void *params, UInt16 flags)
{
    static Char args[40];
    static MenuBarType *bars[2];
    static const Char keys[] = "DAUXFOZq";
    FormType *form;
    UInt16 step;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(4000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    FrmSetFocus(form, FrmGetObjectIndex(form, 4001));
    picture("drawn");
    for (step = 0; step < 60; step++) {
        UInt16 which = any(2), value = any(8), call = any(20), error = 99, tries, sent = 0;
        MenuBarType *active = MenuGetActiveMenu();
        MenuBarType *bar;
        const Char *name;
        EventType event;
        Int32 answer = -1;
        Int32 left;
        UInt16 *words;
        Char *p = args;

        p = next(p, step);
        p = next(p, which);
        next(p, value);
        MemSet(&event, sizeof event, 0);
        switch (call) {
        case 0: case 1:
            name = "MenuInit";
            if (!bars[which])
                bars[which] = MenuInit(which ? 4200 : 4100);
            answer = bars[which] != NULL;
            break;
        case 2:
            name = "MenuDispose";
            if (bars[which]) {
                if (bars[which] == active)
                    MenuSetActiveMenu(NULL);
                MenuDispose(bars[which]);
                bars[which] = NULL;
                answer = 1;
            }
            break;
        case 3: case 4:
            name = "MenuSetActiveMenu";
            bar = value ? bars[which] : NULL;
            bar = MenuSetActiveMenu(bar);
            answer = !bar ? 0 : bar == bars[0] ? 1 : bar == bars[1] ? 2 : 3;
            if (answer == 3)
                MenuDispose(bar);
            break;
        case 5: case 6: case 7:
            name = "MenuDrawMenu";
            if (active)
                MenuDrawMenu(active);
            break;
        case 8: case 9:
            name = "MenuEraseStatus";
            MenuEraseStatus(value & 1 ? active : NULL);
            break;
        case 10:
            name = "FrmDrawForm";
            FrmDrawForm(form);
            break;
        case 11: case 12:
            name = "menu key";
            event.eType = keyDownEvent;
            event.data.keyDown.chr = menuChr;
            event.data.keyDown.modifiers = commandKeyMask;
            answer = MenuHandleEvent(value & 1 ? active : NULL, &event, &error);
            break;
        case 13: case 14:
            name = "command";
            event.eType = keyDownEvent;
            event.data.keyDown.chr = commandChr;
            event.data.keyDown.modifiers = commandKeyMask;
            answer = MenuHandleEvent(value & 1 ? active : NULL, &event, &error);
            break;
        case 15: case 16:
            name = "letter";
            event.eType = keyDownEvent;
            event.data.keyDown.chr = keys[value];
            event.data.keyDown.modifiers = which ? commandKeyMask : 0;
            answer = MenuHandleEvent(NULL, &event, &error);
            break;
        default:
            name = "tap";
            tap(which * 40 + value * 8 + 4, value & 1 ? 8 : 14 + value * 6);
            answer = 0;
            for (tries = 0; tries < 30; tries++) {
                EvtGetEvent(&event, 10);
                if (MenuHandleEvent(NULL, &event, &error))
                    answer++;
                if (event.eType == menuEvent)
                    sent = event.data.menu.itemID;
                if (event.eType == penUpEvent)
                    break;
            }
        }
        for (tries = 0; tries < 6; tries++) {
            EvtGetEvent(&event, 0);
            if (value == 3)
                MenuHandleEvent(NULL, &event, &error);
            if (event.eType == menuEvent)
                sent = event.data.menu.itemID;
        }
        active = MenuGetActiveMenu();
        p = next(probeResult, answer);
        p = next(p, error);
        p = next(p, sent);
        p = next(p, !active ? 0 : active == bars[0] ? 1 : active == bars[1] ? 2 : 3);
        if (active) {
            words = (UInt16 *)((UInt8 *)active + 16);
            p = next(p, words[0]);
            p = next(p, (Int16)words[1]);
            p = next(p, (Int16)words[2]);
        }
        p = next(p, InsPtEnabled());
        left = used() - kept(bars[0]) - kept(bars[1]);
        if (active != bars[0] && active != bars[1])
            left -= kept(active);
        next(p, left);
        probe(name, args, probeResult);
        picture(args);
    }
    probeEnd();
    return 0;
}
