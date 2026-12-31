/*
 * Port D's data, 0xFFFFF419, as the hard buttons are pressed: read as fast
 * as a loop goes while each is held and let go, every value it takes in
 * order; as Palm OS leaves the port, and with its interrupts' edge
 * register, 0xFFFFF41F, nought and all but timer 2 masked, as Galax plays.
 * No button shows, though its interrupt is raised (0xFFFFF310 had its bit),
 * and the pen shows as the lowest bit, which is the power button's to the
 * ROM (+$261AE) and to Galax: taken for the reference's emulator's doing,
 * not a Palm III's.
 */

#include "probe.h"

#define PORT_D (*(volatile UInt8 *)0xFFFFF419L)
#define PORT_D_EDGE (*(volatile UInt8 *)0xFFFFF41FL)
#define MASK (*(volatile UInt32 *)0xFFFFF304L)

static void watch(const Char *name, const Char *with, const Char *press, Boolean galax)
{
    UInt8 seen[8];
    UInt32 mask = MASK, turns;
    UInt8 edge = PORT_D_EDGE;
    UInt16 count = 0;
    Char text[40];

    probe(with, press, "300");
    if (galax) {
        PORT_D_EDGE = 0;
        MASK = 0x00FFFFFFL;
    }
    for (turns = 0; turns < 160000L; turns++) {
        UInt8 now = PORT_D;

        if ((count == 0 || now != seen[count - 1]) && count < 8)
            seen[count++] = now;
    }
    if (galax) {
        PORT_D_EDGE = edge;
        MASK = mask;
    }
    probeHex(text, seen, count);
    probe("port D", name, text);
    EvtFlushKeyQueue();
    EvtFlushPenQueue();
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    watch("down", "button", "press down after 400", false);
    watch("up", "button", "press up after 400", false);
    watch("1", "button", "press 1 after 400", false);
    watch("down, masked", "button", "press down after 400", true);
    watch("up, masked", "button", "press up after 400", true);
    watch("the pen", "pen", "tap 80 80 after 400", false);
    watch("the pen, masked", "pen", "tap 80 80 after 400", true);
    probeEnd();
    return 0;
}
