/*
 * What a program finds when it is launched.
 *
 * This is the probe that holds the oracle's own method to account. Every
 * probe is placed on the device by injection (oracle/README.md, "Getting a
 * probe onto the device"), and launched from there by SysUIAppSwitch. This
 * one is recorded a second time, on a configuration where it is launched
 * as a person would: by a tap of the pen on its icon in the Launcher. The
 * two recordings are held to each other. What differs is what injection
 * changes, and is named.
 *
 * * `launch`: the command, the flags and the parameter block PilotMain is
 *   given.
 * * `self`: the database the system says is running, and what it says of
 *   it. Its dates are the image's, as build-probe.sh pins them.
 * * `ui`: the state of the interface a program starts in: the active form,
 *   the windows, the font, the clipping, the insertion point.
 * * `events`: the first events the system hands it, each asked for with a
 *   timeout of 10 ticks. A `nilEvent` (0) is the queue empty.
 */

#include "probe.h"

static Char *sep(Char *p)
{
    *p++ = ':';
    return p;
}

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

/* Four characters, as a type or a creator is. */
static void fourcc(const Char *function, const Char *args, UInt32 value)
{
    probeResult[0] = (Char)(value >> 24);
    probeResult[1] = (Char)(value >> 16);
    probeResult[2] = (Char)(value >> 8);
    probeResult[3] = (Char)value;
    probeResult[4] = 0;
    probe(function, args, probeResult);
}

static void self(void)
{
    UInt16 card = 99;
    LocalID id = 0;
    Char name[dmDBNameLength];
    UInt16 attributes = 0, version = 0;
    UInt32 created = 0, modified = 0, backedUp = 0, modNum = 0, type = 0, creator = 0;
    LocalID appInfo = 0, sortInfo = 0;
    Err err;

    probeNote("self");
    err = SysCurAppDatabase(&card, &id);
    number("SysCurAppDatabase", "err", err);
    number("SysCurAppDatabase", "card", card);
    number("SysCurAppDatabase", "found", id != 0);

    name[0] = 0;
    err = DmDatabaseInfo(card, id, name, &attributes, &version, &created, &modified, &backedUp, &modNum,
                         &appInfo, &sortInfo, &type, &creator);
    number("DmDatabaseInfo", "err", err);
    probe("DmDatabaseInfo", "name", name);
    number("DmDatabaseInfo", "attributes", attributes);
    number("DmDatabaseInfo", "version", version);
    /* Seconds from 1904 do not fit an Int32: in halves. */
    number("DmDatabaseInfo", "created / 2", (Int32)(created >> 1));
    number("DmDatabaseInfo", "modified / 2", (Int32)(modified >> 1));
    number("DmDatabaseInfo", "backed up", (Int32)backedUp);
    number("DmDatabaseInfo", "modification number", (Int32)modNum);
    number("DmDatabaseInfo", "has app info", appInfo != 0);
    number("DmDatabaseInfo", "has sort info", sortInfo != 0);
    fourcc("DmDatabaseInfo", "type", type);
    fourcc("DmDatabaseInfo", "creator", creator);
}

static void ui(void)
{
    RectangleType clip;
    Char *p;

    probeNote("ui");
    number("FrmGetActiveForm", "is null", FrmGetActiveForm() == 0);
    number("FrmGetActiveFormID", "", FrmGetActiveFormID());
    number("FrmGetFirstForm", "is null", FrmGetFirstForm() == 0);
    number("WinGetDrawWindow", "is the display", WinGetDrawWindow() == WinGetDisplayWindow());
    number("WinGetActiveWindow", "is null", WinGetActiveWindow() == 0);
    number("WinGetActiveWindow", "is the display", WinGetActiveWindow() == WinGetDisplayWindow());
    number("WinGetFirstWindow", "is the display", WinGetFirstWindow() == WinGetDisplayWindow());
    number("FntGetFont", "", FntGetFont());
    number("InsPtEnabled", "", InsPtEnabled());
    number("MenuGetActiveMenu", "is null", MenuGetActiveMenu() == 0);

    WinGetClip(&clip);
    p = probeNumber(probeResult, clip.topLeft.x);
    p = probeNumber(sep(p), clip.topLeft.y);
    p = probeNumber(sep(p), clip.extent.x);
    p = probeNumber(sep(p), clip.extent.y);
    probe("WinGetClip", "", probeResult);
}

static void events(void)
{
    static const Char *const which[] = {"first", "second", "third", "fourth", "fifth", "sixth"};
    EventType event;
    UInt16 i;

    probeNote("events");
    for (i = 0; i < 6; i++) {
        EvtGetEvent(&event, 10);
        number("EvtGetEvent", which[i], event.eType);
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    probeNote("launch");
    number("PilotMain", "cmd", cmd);
    number("PilotMain", "parameter block is null", cmdPBP == 0);
    number("PilotMain", "launchFlags", launchFlags);

    self();
    ui();
    events();
    probeEnd();
    return 0;
}
