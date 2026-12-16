/*
 * SysLibFind: the IrDA Library, which the General panel asks for, and a
 * library there is none of, and Sony's for its screens of high
 * resolution, which Lode Runner asks for, then loads by its type and
 * creator, there being none, and so its Silk library and a game pad's
 * driver; each one's error and reference number. Then
 * ExgLibControl of the IrDA Library, irGetScanningMode, as the General
 * panel asks for Beam Receive: its error, the value and its length.
 */

#include "probe.h"
#include <ExgLib.h>
#include <IrLib.h>

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void find(const Char *name)
{
    UInt16 ref = 0xBEEF;
    Err err = SysLibFind(name, &ref);
    number("error", name, err);
    number("reference", name, ref);
}

static void load(UInt32 creator, const Char *name)
{
    UInt16 ref = 0xBEEF;
    Err err = SysLibLoad('libr', creator, &ref);

    number("load error", name, err);
    number("load reference", name, ref);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    find("IrDA Library");
    find("PalmLoom None");
    find("Sony HR Library");
    load('SlHr', "libr SlHr");
    find("Sony Silk Library");
    load('SeSi', "libr SeSi");
    find("GamePadDriver");
    load('WwWA', "libr WwWA");
    {
        UInt16 ref = 0;
        UInt8 value[4] = {0xAA, 0xAA, 0xAA, 0xAA};
        UInt16 length = sizeof(value);
        Err err;

        SysLibFind("IrDA Library", &ref);
        err = ExgLibControl(ref, irGetScanningMode, value, &length);
        number("control", "error", err);
        number("control", "length", length);
        probeHex(probeResult, value, 4);
        probe("control", "value", probeResult);
    }
    probeEnd();
    return 0;
}
