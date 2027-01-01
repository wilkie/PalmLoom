/*
 * More of what no recording reached: a pull-down one of whose items has
 * the bit that hides it from Palm OS 3.5 on, drawn, its items tapped; the
 * serial link's sockets there are not, open already, all taken and not
 * open. The form and its menu are in unrun4.rcp.
 */

#include "alerts.h"
#include "picture.h"

extern Err slkOpen(void) SYS_TRAP(sysTrapSlkOpen);
extern Err slkClose(void) SYS_TRAP(sysTrapSlkClose);
extern Err slkOpenSocket(UInt16 library, UInt16 *socket, Boolean asked) SYS_TRAP(sysTrapSlkOpenSocket);
extern Err slkCloseSocket(UInt16 socket) SYS_TRAP(sysTrapSlkCloseSocket);
extern Err slkSocketRefNum(UInt16 socket, UInt16 *library) SYS_TRAP(sysTrapSlkSocketRefNum);
extern Err slkSetListener(UInt16 socket, void *listener) SYS_TRAP(sysTrapSlkSetSocketListener);
extern Err slkSetTimeout(UInt16 socket, Int32 timeout) SYS_TRAP(sysTrapSlkSocketSetTimeout);
extern Err slkSend(void *header, void *list) SYS_TRAP(sysTrapSlkSendPacket);
extern Err slkReceive(UInt16 socket, Boolean others, void *header, void *body, UInt16 size, Int32 timeout)
    SYS_TRAP(sysTrapSlkReceivePacket);

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

/* The events that come till it has been quiet, the menu's told. */
static void events(const Char *name, FormType *form, Int16 quiet)
{
    static Char kinds[120];
    Char *p = kinds;
    EventType e;
    UInt16 error;

    while (quiet > 0) {
        EvtGetEvent(&e, 5);
        if (e.eType == nilEvent) {
            quiet--;
            continue;
        }
        if (SysHandleEvent(&e) || MenuHandleEvent(0, &e, &error))
            continue;
        if (e.eType == menuEvent && p < kinds + 100) {
            p = probeNumber(p, e.data.menu.itemID);
            *p++ = ' ';
        }
        FrmHandleEvent(form, &e);
    }
    *p = 0;
    probe("menu events", name, kinds);
}

static void open(FormType *form, const Char *name)
{
    EvtEnqueueKey(menuChr, 0, commandKeyMask);
    events(name, form, 12);
    picture(name);
}

static void menus(FormType *form)
{
    MenuBarType *bar;
    UInt8 *items;
    Int16 i;

    open(form, "whole");
    probe("pen", "tap 20 20 after 100", "150");
    events("whole, the first", form, 20);
    bar = MenuGetActiveMenu();
    number("MenuGetActiveMenu", "", bar != 0);
    if (!bar)
        return;
    /* An item is its ID, its shortcut, its hidden bit and its text. */
    items = (UInt8 *)bar->menus[0].items;
    items[8 + 3] = 0x80;
    for (i = 0; i < 4; i++) {
        static const Char *const taps[] = { "tap 20 20 after 100", "tap 20 29 after 100", "tap 20 38 after 100",
            "tap 20 49 after 100" };

        open(form, i ? "hidden again" : "hidden");
        probe("pen", taps[i], "150");
        events(taps[i], form, 20);
    }
    picture("after");
    EvtEnqueueKey('x', 0, commandKeyMask);
    events("the hidden's shortcut", form, 12);
    EvtEnqueueKey('s', 0, commandKeyMask);
    events("another's shortcut", form, 12);
    picture("after the shortcuts");
}

static void sockets(UInt16 serial)
{
    static UInt8 header[10];
    static UInt16 list[3];
    static UInt32 listener[4];
    UInt16 socket = 9, library = 99;

    number("SlkOpen", "", slkOpen());
    number("SlkOpenSocket", "9 asked", slkOpenSocket(serial, &socket, true));
    socket = 4;
    number("SlkOpenSocket", "4 asked", slkOpenSocket(serial, &socket, true));
    number("SlkOpenSocket", "4 asked again", slkOpenSocket(serial, &socket, true));
    socket = 77;
    number("SlkOpenSocket", "any, none free", slkOpenSocket(serial, &socket, false));
    number("socket", "any, none free", socket);
    number("SlkSocketRefNum", "4", slkSocketRefNum(4, &library));
    number("the serial library's", "4", library == serial);
    number("SlkSocketRefNum", "3", slkSocketRefNum(3, &library));
    number("SlkSocketSetTimeout", "4", slkSetTimeout(4, 50));
    number("SlkSocketSetTimeout", "3", slkSetTimeout(3, 50));
    number("SlkSetSocketListener", "9", slkSetListener(9, 0));
    number("SlkSetSocketListener", "4, none", slkSetListener(4, 0));
    number("SlkSetSocketListener", "4, empty", slkSetListener(4, listener));
    listener[0] = listener[1] = listener[2] = (UInt32)header;
    number("SlkSetSocketListener", "4, no data", slkSetListener(4, listener));
    listener[3] = 1;
    number("SlkSetSocketListener", "3, whole", slkSetListener(3, listener));
    number("SlkSetSocketListener", "3, none", slkSetListener(3, 0));
    number("SlkCloseSocket", "3", slkCloseSocket(3));
    header[4] = 3;
    number("SlkSendPacket", "from 3", slkSend(header, list));
    probeHex(probeResult, header, 10);
    probe("header", "from 3", probeResult);
    number("SlkCloseSocket", "4", slkCloseSocket(4));
    number("SlkCloseSocket", "4 again", slkCloseSocket(4));
    number("SlkClose", "", slkClose());
    number("SlkOpen", "again", slkOpen());
    number("SlkClose", "again", slkClose());
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;
    UInt16 serial = 0;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1400);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    menus(form);
    number("SysLibFind", "", SysLibFind("Serial Library", &serial));
    sockets(serial);
    alertsOpen();
    {
        static UInt8 header[10];

        ALERTS("SlkReceivePacket", "3", slkReceive(3, false, header, header, 1, 10));
        ALERTS("SlkReceivePacket", "7", slkReceive(7, false, header, header, 1, 10));
    }
    alertsClose();
    probeEnd();
    return 0;
}
