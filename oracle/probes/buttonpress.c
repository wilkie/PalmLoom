/*
 * A hard button pressed (oracle/host/record.lua, "button"): the first,
 * the Date Book's, held 50 milliseconds while the probe waits in its own
 * event loop, each event it gets recorded -- its type, a key's character,
 * key code and modifiers -- and SysHandleEvent's answer. Pressed three
 * times: the button given to the probe itself; as the reset leaves it,
 * the Date Book's; given to a creator no program has. The button given
 * back to the Date Book after. Then the scroll button's halves likewise:
 * up, down, up again. (Buttons 2 to 4 are not pressed: in MAME each
 * stops the machine in the debugger, "cjksbreak", on either ROM.)
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static UInt32 own(void)
{
    UInt16 card;
    LocalID id;
    UInt32 creator = 0;

    SysCurAppDatabase(&card, &id);
    DmDatabaseInfo(card, id, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, &creator);
    return creator;
}

static void press(const Char *label, const Char *ask)
{
    EventType event;
    UInt16 waits;

    probe("button", ask, "50");
    for (waits = 0; waits < 100; waits++) {
        EvtGetEvent(&event, 1);
        if (event.eType == nilEvent)
            continue;
        number(label, "event", event.eType);
        if (event.eType == keyDownEvent) {
            number(label, "chr", event.data.keyDown.chr);
            number(label, "keyCode", event.data.keyDown.keyCode);
            number(label, "modifiers", event.data.keyDown.modifiers);
        }
        number(label, "handled", SysHandleEvent(&event));
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    PrefSetPreference(prefHard1CharAppCreator, own());
    press("own", "press 1 after 100");
    PrefSetPreference(prefHard1CharAppCreator, 'date');
    press("date book", "press 1 after 100");
    PrefSetPreference(prefHard1CharAppCreator, 'zzzz');
    press("none", "press 1 after 100");
    press("up", "press up after 100");
    press("down", "press down after 100");
    press("up again", "press up after 100");
    PrefSetPreference(prefHard1CharAppCreator, 'date');
    probeEnd();
    return 0;
}
